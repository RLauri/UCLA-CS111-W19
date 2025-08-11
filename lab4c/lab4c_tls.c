// #include <mraa/gpio.h>
#include <mraa/aio.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <poll.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <time.h>
#include <getopt.h>
#include <errno.h>
#include <netdb.h>

#include "lab4c.h"

// // follows GPIO interrupt format from examples
// void buttonInterruption()
// {
//     run_flag = 0;
// }   

void doBufferWrites(char* buffer, int bufferSize, bool logFileEnabled, int logFileFd, bool isCommand, SSL *ssl)
{
    // don't write commands to stdout
    if (isCommand == false)
        SSL_write(ssl, buffer, bufferSize);
    if (logFileEnabled)
    {
        write(logFileFd, buffer, bufferSize);
    }
}

void detectedOptionError(char* logFileName, bool logFileEnabled, char* hostName, bool hostNameSet)
{
    fprintf(stderr, "Invalid Command entered!\n\n"
        "Usage:\n\n"
        "'--period=SECONDS' where SECONDS is the number of seconds in between temp readings (default: 1 second)\n"
        "'--log=FILENAME' where FILENAME is the name of the file to log data to (will be created)\n"
        "'--scale=TYPE' where TYPE is 'C' or 'F' for Celsius or Fahrenheit readings (default: Fahrenheit)\n"
    );
    if (logFileEnabled)
        free(logFileName);
    if (hostNameSet)
        free(hostName);
    exit(1);
}

float getTemperature(uint16_t reading, bool isCelsius)
{
    // uses algorithm from Beaglebone docs
    float R = 1023.0/reading-1.0;
    R = R0*R;

    float temperature = (1.0/(log(R/R0)/B+1/298.15)-273.15); // converts Kelvin to Celsius

    if (isCelsius)
        return temperature;
    else
        return (temperature * 1.8 + 32.0); // Celsius to Fahrenheit: C * 9/5 + 32

}

int main(int argc, char** argv)
{
    static struct option long_options[] =
    {
        {"period", required_argument, NULL, OPT_PERIOD},
        {"scale",  required_argument, NULL, OPT_SCALE},
        {"log",    required_argument, NULL, OPT_LOG},
        {"host",   required_argument, NULL, OPT_HOST},
        {"id",     required_argument, NULL, OPT_ID},
        {0,        0,                 0,    0}
    };

    struct timeval tv, lastTv;
    struct addrinfo hints;
    struct addrinfo *result, *rp;
    struct tm* tm;
    int opt, logFileFd, readingsBufSize, id, sfd, s;
    uint16_t tempReading;
    uint32_t commandLength, commandStringSize;
    unsigned long long period;
    float temperature;
    bool isCelsius, logFileEnabled, stopped, hostNameSet, sslCreationError;
    char *logFileName, *command, *hostName;
    char readingsBuf[25], initialIDCommand[14];

    period = 1000;
    isCelsius = false;
    logFileEnabled = false;
    hostNameSet = false;
    sslCreationError = false;
    id = 0;

    while ((opt = getopt_long(argc, argv, ":", long_options, NULL)) != -1)
    {
        switch (opt)
        {
            case OPT_PERIOD :
                period = (unsigned long long) 1000 * strtol(optarg, NULL, 10);
                if (period <= 0)
                    detectedOptionError(logFileName, logFileEnabled, hostName, hostNameSet);                
                break;
            case OPT_SCALE :
                if (strlen(optarg) == 1 && optarg[0] == 'C')
                    isCelsius = true;
                else if (strlen(optarg) == 1 && optarg[0] == 'F')
                    isCelsius = false;
                else
                    detectedOptionError(logFileName, logFileEnabled, hostName, hostNameSet);                
                break;
            case OPT_LOG : 
                if (logFileEnabled)
                    free(logFileName);
                else
                    logFileEnabled = true;
                logFileName = malloc( sizeof(*logFileName) * strlen(optarg) + 1);
                strcpy(logFileName, optarg);
                break;
            case OPT_ID:
                if (strlen(optarg) != 9)
                    detectedOptionError(logFileName, logFileEnabled, hostName, hostNameSet);      
                else
                    id = strtol(optarg, NULL, 10);
                break;
            case OPT_HOST:
                if (hostNameSet)
                    free(hostName);
                else
                    hostNameSet = true;
                hostName = malloc( sizeof(*hostName) * strlen(optarg) + 1);
                strcpy(hostName, optarg);
                break;
            default:
                detectedOptionError(logFileName, logFileEnabled, hostName, hostNameSet);
                break;
        }   
    }

    // port must be above 1024, other args are all mandatory too
    if (logFileEnabled == false || id == 0 || hostNameSet == false || strtol(argv[argc-1], NULL, 10) <= 1024)
        detectedOptionError(logFileName, logFileEnabled, hostName, hostNameSet);

    // mraa_gpio_context button;
    mraa_aio_context thermistor;

    // button = mraa_gpio_init(60);
    thermistor = mraa_aio_init(1);

    // mraa_gpio_dir(button, MRAA_GPIO_IN);
    // mraa_gpio_isr(button, MRAA_GPIO_EDGE_RISING, &buttonInterruption, NULL);

    // sets stdin and stdout to nonblocking mode (believe this might not always work with stdout based on docs)
    fcntl(0, F_SETFL, O_NONBLOCK);
    fcntl(1, F_SETFL, O_NONBLOCK);
    
    // creates log file in append and nonblocking mode with default permissions
    logFileFd = open(logFileName, O_CREAT|O_WRONLY|O_TRUNC|O_NONBLOCK|O_APPEND, 0644);
    if (logFileFd == -1)
    {
        fprintf(stderr, "Error: couldn't create log file '%s'\n"
            "Error code: %s\n",
            logFileName, strerror(errno)
        );
        fflush(stderr);
        mraa_aio_close(thermistor);
        free(logFileName);
        free(hostName);
        exit(1);
    }
    else
        free(logFileName);


    // section was adapted where needed from manual client example for getaddrinfo() as according to Piazza ¯\_(ツ)_/¯
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_UNSPEC;    /* Allow IPv4 or IPv6 */
    hints.ai_socktype = SOCK_STREAM; /* sets to TCP socket */
    hints.ai_flags = 0;
    hints.ai_protocol = 0;          /* Any protocol */

    s = getaddrinfo(hostName, argv[argc-1], &hints, &result);
    if (s != 0) {
        fprintf(stderr, "getaddrinfo error: %s\n", gai_strerror(s));
        free(hostName);
        close(logFileFd);
        mraa_aio_close(thermistor);
        exit(1);
    }
    else
        free(hostName);

        /* getaddrinfo() returns a list of address structures.
       Try each address until we successfully connect(2).
       If socket(2) (or connect(2)) fails, we (close the socket
       and) try the next address. */

    for (rp = result; rp != NULL; rp = rp->ai_next) {
        sfd = socket(rp->ai_family, rp->ai_socktype,
                     rp->ai_protocol);
        if (sfd == -1)
            continue;

        if (connect(sfd, rp->ai_addr, rp->ai_addrlen) != -1)
            break;                  /* Success */

        close(sfd);
    }

    if (rp == NULL) {               /* No address succeeded */
        fprintf(stderr, "Error: could not connect to the host. Exiting now.\n");
        close(logFileFd);
        mraa_aio_close(thermistor);
        exit(1);
    }
    else
        freeaddrinfo(result);

    fcntl(sfd, O_NONBLOCK);

    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();

    SSL *sslPtr;
    SSL_CTX *sslContext = SSL_CTX_new(TLSv1_client_method());
    if (sslContext == NULL)
        sslCreationError = false;
    else
    {
        sslPtr = SSL_new(sslContext);
        if (sslPtr == NULL || SSL_set_fd(sslPtr, sfd) != 1)
            sslCreationError = true;
    }

    if (sslCreationError == true || SSL_connect(sslPtr) != 1)
    {
        // mraa_gpio_close(button);
        mraa_aio_close(thermistor);
        // free(command);
        if (logFileEnabled)
            close(logFileFd);
        close(sfd);
        fprintf(stderr, "Error creating SSL connection. Exiting Now.\n");
        fflush(stderr);
        exit(1);
    }

    snprintf(initialIDCommand, 14, "ID=%09d\n", id);
    doBufferWrites(initialIDCommand, 13, logFileEnabled, logFileFd, false, sslPtr);


    struct pollfd pollStruct;
    pollStruct.fd = sfd;
    pollStruct.events = POLLIN;

    gettimeofday(&lastTv, NULL);

    stopped = false;

    commandLength = 0;
    commandStringSize = 50;
    command = malloc(sizeof(*command) * commandStringSize);


    while (run_flag)
    {
        if (stopped == false)
        {
            gettimeofday(&tv, NULL);
            tm = localtime(&tv.tv_sec);
            if (( (unsigned long long) (tv.tv_sec - lastTv.tv_sec) * 1000000) + (unsigned long long) (tv.tv_usec - lastTv.tv_usec) > (unsigned long long) (period * 1000))
            {
                // fprintf(stdout, "reading temp\n");
                fflush(stdout);
                tempReading = mraa_aio_read(thermistor);
                temperature = getTemperature(tempReading, isCelsius);
                snprintf(readingsBuf, 25, "%02d:%02d:%02d %0.1f\n", 
                    tm->tm_hour, tm->tm_min, tm->tm_sec, temperature
                );
                readingsBufSize = strlen(readingsBuf);
                doBufferWrites(readingsBuf, readingsBufSize, logFileEnabled, logFileFd, false, sslPtr);
                lastTv = tv;
            }
        }
        poll(&pollStruct, 1, 100);
        if (pollStruct.revents == POLLIN)
        {
            while (SSL_read(sslPtr, &command[commandLength], 1) == 1)
            {
                if (command[commandLength] == '\n')
                {
                    if (strncmp(command, "SCALE=F", 7) == 0)
                    {
                        isCelsius = false;
                        doBufferWrites(command, 8, logFileEnabled, logFileFd, true, sslPtr);
                    }
                    else if (strncmp(command, "SCALE=C", 7) == 0)
                    {
                        isCelsius = true;
                        doBufferWrites(command, 8, logFileEnabled, logFileFd, true, sslPtr);
                    }
                    else if (strncmp(command, "STOP", 4) == 0)
                    {
                        stopped = true;
                        doBufferWrites(command, 5, logFileEnabled, logFileFd, true, sslPtr);
                    }
                    else if (strncmp(command, "START", 5) == 0)
                    {
                        stopped = false;
                        doBufferWrites(command, 6, logFileEnabled, logFileFd, true, sslPtr);
                    }
                    else if (strncmp(command, "OFF", 3) == 0)
                    {
                        run_flag = 0;
                        doBufferWrites(command, 4, logFileEnabled, logFileFd, true, sslPtr);
                        break;
                    }
                    else if (strncmp(command, "LOG", 3) == 0)
                        doBufferWrites(command, commandLength + 1, logFileEnabled, logFileFd, true, sslPtr);
                    else if (strncmp(command, "PERIOD=", 7) == 0)
                    {
                        int periodStrLen = commandLength - 7;
                        char periodStr[periodStrLen];
                        // allows for reading in long periods
                        for (int i = 0; i != periodStrLen; i++)
                        {
                            periodStr[i] = command[i + 7];
                        }
                        period = (unsigned long long) 1000 * strtol(periodStr, NULL, 10);
                        doBufferWrites(command, commandLength + 1, logFileEnabled, logFileFd, true, sslPtr);
                    }
                    else
                        doBufferWrites(command, commandLength + 1, logFileEnabled, logFileFd, true, sslPtr);
                    commandLength = 0;
                    // for some reason my Beaglebone would randomly hang after taking in full commands
                    // could be due to using USB over ethernet instead of wifi (apartment router wouldn't provision connmanctl)
                    // breaking after reading in each command solved the issue and has minimal overhead (just extra poll and timeval calcs)
                    break;
                }
                else
                    commandLength++;
                // reallocation of command buffer for long logs
                if (commandLength == commandStringSize)
                {
                    commandStringSize *= 2;
                    char* temp = realloc(command, commandStringSize);
                    if (temp == NULL)
                    {
                        fprintf(stderr, "Error: couldn't resize command buffer.\n");
                        fflush(stderr);
                        free(command);
                        if (logFileEnabled == true)
                            close(logFileFd);
                        mraa_aio_close(thermistor);
                        close(sfd);
                        exit(1);
                    }
                    else
                        command = temp;
                }
            }
        }
    }
    
    gettimeofday(&tv, NULL);
    tm = localtime(&tv.tv_sec);
    snprintf(readingsBuf, 25, "%02d:%02d:%02d SHUTDOWN\n", 
        tm->tm_hour, tm->tm_min, tm->tm_sec
    );
    readingsBufSize = strlen(readingsBuf);
    doBufferWrites(readingsBuf, readingsBufSize, logFileEnabled, logFileFd, false, sslPtr);

    // mraa_gpio_close(button);
    SSL_shutdown(sslPtr);
    SSL_free(sslPtr);
    mraa_aio_close(thermistor);
    free(command);
    if (logFileEnabled)
        close(logFileFd);
    close(sfd);

    return 0;
}
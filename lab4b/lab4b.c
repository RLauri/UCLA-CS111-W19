#include <mraa/gpio.h>
#include <mraa/aio.h>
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
#include <time.h>
#include <getopt.h>
#include <errno.h>

#include "lab4b.h"

void buttonInterruption()
{
    run_flag = 0;
}   

void doBufferWrites(char* buffer, int bufferSize, bool logFileEnabled, int logFileFd, bool isCommand)
{
    if (isCommand == false)
        write(1, buffer, bufferSize);
    if (logFileEnabled)
    {
        write(logFileFd, buffer, bufferSize);
    }
}

void detectedOptionError(char* logFileName, bool logFileEnabled)
{
    fprintf(stderr, "Invalid Command entered!\n\n"
        "Usage:\n\n"
        "'--period=SECONDS' where SECONDS is the number of seconds in between temp readings (default: 1 second)\n"
        "'--log=FILENAME' where FILENAME is the name of the file to log data to (will be created)\n"
        "'--scale=TYPE' where TYPE is 'C' or 'F' for Celsius or Fahrenheit readings (default: Fahrenheit)\n"
    );
    if (logFileEnabled)
        free(logFileName);
    exit(1);
}

float getTemperature(uint16_t reading, bool isCelsius)
{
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
        {0,        0,                 0,    0}
    };

    struct timeval tv, lastTv;
    struct timezone tz;
    struct tm* tm;
    int opt, logFileFd, readingsBufSize;
    uint16_t tempReading;
    uint32_t commandLength, commandStringSize;
    unsigned long long period;
    float temperature;
    bool isCelsius, logFileEnabled, stopped;
    char *logFileName, *command;
    char readingsBuf[25];

    period = 1000;
    isCelsius = false;
    logFileEnabled = false;

    while ((opt = getopt_long(argc, argv, ":", long_options, NULL)) != -1)
    {
        switch (opt)
        {
            case OPT_PERIOD :
                period = (unsigned long long) 1000 * strtol(optarg, NULL, 10);
                if (period <= 0)
                    detectedOptionError(logFileName, logFileEnabled);
                break;
            case OPT_SCALE :
                if (strlen(optarg) == 1 && optarg[0] == 'C')
                    isCelsius = true;
                else if (strlen(optarg) == 1 && optarg[0] == 'F')
                    isCelsius = false;
                else
                    detectedOptionError(logFileName, logFileEnabled);
                break;
            case OPT_LOG : 
                if (logFileEnabled)
                    free(logFileName);
                else
                    logFileEnabled = true;
                logFileName = malloc( sizeof(*logFileName) * strlen(optarg) + 1);
                strcpy(logFileName, optarg);
                break;
            default:
                detectedOptionError(logFileName, logFileEnabled);
                break;
        }   
    }


    mraa_gpio_context button;
    mraa_aio_context thermistor;


    button = mraa_gpio_init(60);
    thermistor = mraa_aio_init(1);

    mraa_gpio_dir(button, MRAA_GPIO_IN);
    mraa_gpio_isr(button, MRAA_GPIO_EDGE_RISING, &buttonInterruption, NULL);

    // sets stdin and stdout to nonblocking mode
    fcntl(0, F_SETFL, O_NONBLOCK);
    fcntl(1, F_SETFL, O_NONBLOCK);
    if (logFileEnabled)
    {
        logFileFd = open(logFileName, O_CREAT|O_WRONLY|O_TRUNC|O_NONBLOCK|O_APPEND, 0644);
        if (logFileFd == -1)
        {
            fprintf(stderr, "Error: couldn't create log file '%s'\n"
                "Error code: %s\n",
                logFileName, strerror(errno)
            );
            fflush(stderr);
            mraa_aio_close(thermistor);
            mraa_gpio_close(button);
            free(logFileName);  
            exit(1);
        }
        else
            free(logFileName);
    }

    struct pollfd pollStruct;
    pollStruct.fd = 0;
    pollStruct.events = POLLIN;

    gettimeofday(&lastTv, &tz);

    stopped = false;

    commandLength = 0;
    commandStringSize = 50;
    command = malloc(sizeof(*command) * commandStringSize);

    while (run_flag)
    {
        if (stopped == false)
        {
            gettimeofday(&tv, &tz);
            tm = localtime(&tv.tv_sec);
            if (( (unsigned long long) (tv.tv_sec - lastTv.tv_sec) * 1000000) + (unsigned long long) (tv.tv_usec - lastTv.tv_usec) > (unsigned long long) (period * 1000))
            {
                tempReading = mraa_aio_read(thermistor);
                temperature = getTemperature(tempReading, isCelsius);
                snprintf(readingsBuf, 25, "%02d:%02d:%02d %0.1f\n", 
                    tm->tm_hour, tm->tm_min, tm->tm_sec, temperature
                );
                readingsBufSize = strlen(readingsBuf);
                doBufferWrites(readingsBuf, readingsBufSize, logFileEnabled, logFileFd, false);
                lastTv = tv;
            }
        }
        poll(&pollStruct, 1, 100);
        if (pollStruct.revents == POLLIN)
        {
            while (read(0, &command[commandLength], 1) == 1)
            {
                if (command[commandLength] == '\n')
                {
                    if (strncmp(command, "SCALE=F", 7) == 0)
                    {
                        isCelsius = false;
                        doBufferWrites(command, 8, logFileEnabled, logFileFd, true);
                    }
                    else if (strncmp(command, "SCALE=C", 7) == 0)
                    {
                        isCelsius = true;
                        doBufferWrites(command, 8, logFileEnabled, logFileFd, true);
                    }
                    else if (strncmp(command, "STOP", 4) == 0)
                    {
                        stopped = true;
                        doBufferWrites(command, 5, logFileEnabled, logFileFd, true);
                    }
                    else if (strncmp(command, "START", 5) == 0)
                    {
                        stopped = false;
                        doBufferWrites(command, 6, logFileEnabled, logFileFd, true);
                    }
                    else if (strncmp(command, "OFF", 3) == 0)
                    {
                        run_flag = 0;
                        doBufferWrites(command, 4, logFileEnabled, logFileFd, true);
                        break;
                    }
                    else if (strncmp(command, "LOG", 3) == 0)
                        doBufferWrites(command, commandLength + 1, logFileEnabled, logFileFd, true);
                    else if (strncmp(command, "PERIOD=", 7) == 0)
                    {
                        int periodStrLen = commandLength - 7;
                        char periodStr[periodStrLen];
                        for (int i = 0; i != periodStrLen; i++)
                        {
                            periodStr[i] = command[i + 7];
                        }
                        period = (unsigned long long) 1000 * strtol(periodStr, NULL, 10);
                        doBufferWrites(command, commandLength + 1, logFileEnabled, logFileFd, true);
                    }
                    else
                        doBufferWrites(command, commandLength + 1, logFileEnabled, logFileFd, true);
                    commandLength = 0;
                }
                else
                    commandLength++;
                if (commandLength == commandStringSize)
                {
                    commandStringSize *= 2;
                    char* temp = realloc(command, commandStringSize);
                    if (temp == NULL)
                    {
                        fprintf(stderr, "Error: couldn't resize command buffer.\n");
                        free(command);
                        if (logFileEnabled == true)
                            close(logFileFd);
                        mraa_gpio_close(button);
                        mraa_aio_close(thermistor);
                        exit(1);
                    }
                    else
                        command = temp;
                }
            }
        }
    }
    
    gettimeofday(&tv, &tz);
    tm = localtime(&tv.tv_sec);
    snprintf(readingsBuf, 25, "%02d:%02d:%02d SHUTDOWN\n", 
        tm->tm_hour, tm->tm_min, tm->tm_sec
    );
    readingsBufSize = strlen(readingsBuf);
    doBufferWrites(readingsBuf, readingsBufSize, logFileEnabled, logFileFd, false);

    mraa_gpio_close(button);
    mraa_aio_close(thermistor);
    if (logFileEnabled == true)
        close(logFileFd);
    free(command);

    return 0;
}
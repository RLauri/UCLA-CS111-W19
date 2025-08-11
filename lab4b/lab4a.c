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

#include "lab4a.h"

void buttonInterruption()
{
    run_flag = 0;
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

    struct timeval tv;
    struct timezone tz;
    struct tm* tm;
    int opt, logFileFd;
    uint16_t tempReading;
    long int period;
    float temperature;
    bool isCelsius, logFileEnabled;
    char *logFileName;

    period = 1;
    isCelsius = false;
    logFileEnabled = false;

    while ((opt = getopt_long(argc, argv, ":", long_options, NULL)) != -1)
    {
        switch (opt)
        {
            case OPT_PERIOD :
                period = strtol(optarg, NULL, 10);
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
        logFileFd = open(logFileName, O_CREAT|O_WRONLY|O_TRUNC|O_NONBLOCK|O_APPEND, 0644);
   
    while (run_flag)
    {
        tempReading = mraa_aio_read(thermistor);
        gettimeofday(&tv, &tz);
        tm = localtime(&tv.tv_sec);
        temperature = getTemperature(tempReading, isCelsius);
        fprintf(stdout, "%02d:%02d:%02d %0.1f\n", 
            tm->tm_hour, tm->tm_min, tm->tm_sec, temperature
        );
        sleep(period);
    }
    

    mraa_gpio_close(button);
    mraa_aio_close(thermistor);
}
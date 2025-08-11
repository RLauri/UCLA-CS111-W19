#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include <getopt.h>
#include <sched.h>
#include <string.h>

#include "lab2_add.h"

// piazza said global needed to be kept :/
int opt_yield;
 
void add(long long *pointer, long long value) 
{
    long long sum = *pointer + value;
    if (opt_yield)
            sched_yield();
    *pointer = sum;
}

void getTime(struct timespec *tp, int *exitStatus)
{
    if(clock_gettime(CLOCK_MONOTONIC, tp) == -1)
        *exitStatus = 1;
}

void *threadLocker(void *ptr)
{
    struct threadArguments* threadArgs = (struct threadArguments*) ptr;
    long long oldval, newval;
    for (long long value = 1; value != -3; value -= 2)
    {
        for (int iterations = 0; iterations != threadArgs->numIterations; iterations++)
        {
            switch (threadArgs->syncOption) 
            {
                case OPT_MUTEX :
                    pthread_mutex_lock(&threadArgs->mutexLock);
                    add(&threadArgs->counter, value);
                    pthread_mutex_unlock(&threadArgs->mutexLock);
                    break;
                case OPT_SPIN :
                    while (__sync_lock_test_and_set(&threadArgs->spinLock, 1)) {}
                    add(&threadArgs->counter, value);
                    __sync_lock_release(&threadArgs->spinLock);
                    break;
                case OPT_COMPARE :
                    while (1)
                    {
                        oldval = threadArgs->counter;
                        newval = oldval + value;
                        if (opt_yield)
                            sched_yield();
                        if (__sync_val_compare_and_swap(&threadArgs->counter, oldval, newval) == oldval)
                            break;
                        else
                            continue;
                    }
                    break;
                default :
                    add(&threadArgs->counter, value);
                    break;
            }
        }
    }
    return NULL;
}

void setNums(int* count, int* exitStatus, void* optarg)
{
    int temp;
    temp = atoi(optarg);
    if (temp > 0)
        *count = temp;
    else 
        *exitStatus = 1;
}

int main(int argc, char** argv)
{
    static struct option long_options[] = {
        {"threads",    required_argument, NULL, OPT_THREADS},
        {"iterations", required_argument, NULL, OPT_ITERATIONS},
        {"yield",      no_argument,       NULL, OPT_YIELD},
        {"sync",       required_argument, NULL, OPT_SYNC},
        {0,            0,                 0,    0}
    };

    struct threadArguments threadArgs;
    int numThreads, opt, exitStatus, temp;
    numThreads = 1;
    threadArgs.numIterations = 1;
    threadArgs.counter = 0;
    threadArgs.syncOption = 0;
    exitStatus = 0;
    // option parsing
    while ((opt = getopt_long(argc, argv, ":", long_options, NULL)) != -1)
    {
        switch(opt)
        {
            case OPT_THREADS:
                setNums(&numThreads, &exitStatus, optarg);
                break;
            case OPT_ITERATIONS:
                setNums(&threadArgs.numIterations, &exitStatus, optarg);
                break;
            case OPT_YIELD:
                opt_yield = 1;
                break;
            case OPT_SYNC:
                threadArgs.syncOption = optarg[0];
                break;
            default:
                exitStatus = 1;
                break;
        }
    }

    struct timespec startTime, endTime;
    getTime(&startTime, &exitStatus);

    pthread_t* threadIds = malloc(sizeof(*threadIds) * numThreads);

    if (pthread_mutex_init(&threadArgs.mutexLock, NULL) != 0)
        exitStatus = 1;
    threadArgs.spinLock = 0;

    for (temp = 0; temp != numThreads; temp++)
    {
        if (pthread_create(&threadIds[temp], NULL, threadLocker, (void*) &threadArgs) != 0)
            exitStatus = 1;
    }
    
    for (temp = 0; temp != numThreads; temp++)
    {
        if (pthread_join(threadIds[temp], NULL) != 0)
            exitStatus = 1;
    }

    getTime(&endTime, &exitStatus);
    long long timeElapsed, operationCount, averageOperationTime;


    operationCount = numThreads * threadArgs.numIterations * 2;

    timeElapsed = ((long long) endTime.tv_sec - (long long) startTime.tv_sec) * 1000000000LL + (endTime.tv_nsec - startTime.tv_nsec);
    averageOperationTime = timeElapsed / operationCount;

    char name[15] = "add";
    char none[6]  = "-none";
    char yield[7] = "-yield";
    char m[3] = "-m";
    char s[3] = "-s";
    char c[3] = "-c";
    if (opt_yield)
        strcat(name, yield);
    switch(threadArgs.syncOption)
    {
        case OPT_MUTEX:
            strcat(name, m);
            break;
        case OPT_SPIN:
            strcat(name, s);
            break;
        case OPT_COMPARE:
            strcat(name, c);
            break;
        default:
            strcat(name, none);
            break;
    }

    fprintf(stdout, "%s,%d,%d,%lld,%lld,%lld,%lld\n", name, numThreads, threadArgs.numIterations,
        operationCount, timeElapsed, averageOperationTime, threadArgs.counter);
    fflush(stdout);
    return exitStatus;
}

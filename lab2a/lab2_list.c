#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include <getopt.h>
#include <sched.h>
#include <string.h>
#include <signal.h>

#include "lab2_list.h"
#include "SortedList.h"

int opt_yield;
 
void sigsegv_handler(int sig)
{
    fprintf(stderr, "segmentation fault encountered; found by signal %d! Exiting program...\n", sig);
    exit(2);
}

void getTime(struct timespec *tp, int *exitStatus)
{
    if(clock_gettime(CLOCK_MONOTONIC, tp) == -1)
        *exitStatus = 1;
}

void *threadLocker(void *ptr)
{
    struct threadArguments* threadArgs = (struct threadArguments*) ptr;
    int temp;
    for (temp = 0; temp != threadArgs->numIterations; temp++)
    {
        switch(threadArgs->syncOption)
        {
            case OPT_NOSYNC:
                SortedList_insert(threadArgs->masterList, &threadArgs->elements[temp]);
                break;
            case OPT_MUTEX:
                pthread_mutex_lock(threadArgs->mutexLock);
                SortedList_insert(threadArgs->masterList, &threadArgs->elements[temp]);                
                pthread_mutex_unlock(threadArgs->mutexLock);
                break;
            case OPT_SPIN:
                while (__sync_lock_test_and_set(threadArgs->spinLock, 1)) {}
                SortedList_insert(threadArgs->masterList, &threadArgs->elements[temp]);                
                __sync_lock_release(threadArgs->spinLock);
                break;
        }
    }

    int length;
    switch(threadArgs->syncOption)
    {
        case OPT_NOSYNC:
            length = SortedList_length(threadArgs->masterList);   
            break;
        case OPT_MUTEX:
            pthread_mutex_lock(threadArgs->mutexLock);
            length = SortedList_length(threadArgs->masterList);                
            pthread_mutex_unlock(threadArgs->mutexLock);
            break;
        case OPT_SPIN:
            while (__sync_lock_test_and_set(threadArgs->spinLock, 1)) {}
            length = SortedList_length(threadArgs->masterList);                
            __sync_lock_release(threadArgs->spinLock);
            break;
    }
    if (length < threadArgs->numIterations)
    {
        fprintf(stderr, "Less than desired amount of elements present in list.\n");
        exit(2);
    }
    SortedListElement_t* elementToDelete;
    for (temp = 0; temp != threadArgs->numIterations; temp++)
    {
        switch(threadArgs->syncOption)
        {
            case OPT_NOSYNC:
                elementToDelete = SortedList_lookup(threadArgs->masterList, threadArgs->elements[temp].key);
                if (elementToDelete == NULL)
                {
                    fprintf(stderr, "couldn't find element in list.\n");
                    exit(2);
                }         
                else if (SortedList_delete(elementToDelete) != 0)  
                {
                    fprintf(stderr, "couldn't delete element in list.\n");
                    exit(2);
                }   
                break;
            case OPT_MUTEX:
                pthread_mutex_lock(threadArgs->mutexLock);
                elementToDelete = SortedList_lookup(threadArgs->masterList, threadArgs->elements[temp].key);
                if (elementToDelete == NULL || SortedList_delete(elementToDelete) != 0)
                {
                    fprintf(stderr, "couldn't find/delete element in list.\n");
                    exit(2);
                }   
                pthread_mutex_unlock(threadArgs->mutexLock);
                break;
            case OPT_SPIN:
                while (__sync_lock_test_and_set(threadArgs->spinLock, 1)) {}
                elementToDelete = SortedList_lookup(threadArgs->masterList, threadArgs->elements[temp].key);
                if (elementToDelete == NULL || SortedList_delete(elementToDelete) != 0)
                {
                    fprintf(stderr, "couldn't find/delete element in list.\n");
                    exit(2);
                }                   
                __sync_lock_release(threadArgs->spinLock);
                break;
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

void yieldToTheMan(int* exitStatus, char* options)
{
    size_t optionLength = strlen(optarg);
    if (optionLength == 0)
        return;
    else if (optionLength > 3)
    {
        *exitStatus = 1;
        return;
    }
    
    opt_yield = 0;
    for (size_t i = 0; i < optionLength; i++)
    {
        switch (options[i])
        {
            case OPT_INSERT:
                opt_yield |= INSERT_YIELD;
                break;
            case OPT_DELETE:
                opt_yield |= DELETE_YIELD;
                break;
            case OPT_LOOKUPS:
                opt_yield |= LOOKUP_YIELD;
                break;
            default:
                *exitStatus = 1;
                break;
        }
    }
}

int main(int argc, char** argv)
{
    static struct option long_options[] = {
        {"threads",    required_argument, NULL, OPT_THREADS},
        {"iterations", required_argument, NULL, OPT_ITERATIONS},
        {"yield",      optional_argument, NULL, OPT_YIELD},
        {"sync",       required_argument, NULL, OPT_SYNC},
        {0,            0,                 0,    0}
    };

    struct threadArguments* threadArgs;
    int numThreads, opt, exitStatus, temp;
    pthread_mutex_t mutexLock;
    volatile int spinLock;
    int numIterations;
    char syncOption;
    numThreads = 1;
    numIterations = 1;
    exitStatus = 0;
    syncOption = OPT_NOSYNC;
    // option parsing
    while ((opt = getopt_long(argc, argv, ":", long_options, NULL)) != -1)
    {
        switch(opt)
        {
            case OPT_THREADS:
                setNums(&numThreads, &exitStatus, optarg);
                break;
            case OPT_ITERATIONS:
                setNums(&numIterations, &exitStatus, optarg);
                break;
            case OPT_YIELD:
                yieldToTheMan(&exitStatus, (char*) optarg);
                break;
            case OPT_SYNC:
                if (optarg[0] != OPT_SPIN && optarg[0] != OPT_MUTEX)
                    exitStatus = 1;
                else 
                    syncOption = optarg[0];
                break;
            default:
                exitStatus = 1;
                break;
        }
    }

    if (pthread_mutex_init(&mutexLock, NULL) != 0)
        exitStatus = 1;
    spinLock = 0;

    // generating elements for threads
    SortedList_t masterList;
    masterList.next = NULL;
    masterList.prev = NULL;
    masterList.key = NULL;
    char keyArray[257];
    int temp2;
    for (temp = 0; temp != 256; temp++)
        keyArray[temp] = temp;
    SortedListElement_t** elementArray;
    elementArray = malloc(numThreads * sizeof(*elementArray));
    threadArgs = calloc(numThreads, sizeof(*threadArgs));
    for (temp = 0; temp != numThreads; temp++)
    {
        elementArray[temp] = malloc(numIterations * sizeof(**elementArray));
        srandom(temp);
        for (temp2 = 0; temp2 != numIterations; temp2++)
        {
            elementArray[temp][temp2].key = &keyArray[random() % 256];
        }
        threadArgs[temp].numIterations = numIterations;
        threadArgs[temp].elements = elementArray[temp];
        threadArgs[temp].spinLock = &spinLock;
        threadArgs[temp].mutexLock = &mutexLock;
        threadArgs[temp].syncOption = syncOption;
        threadArgs[temp].masterList = &masterList;
    }
    signal(SIGSEGV, sigsegv_handler);

    // grabbing starttime
    struct timespec startTime, endTime;
    getTime(&startTime, &exitStatus);

    pthread_t* threadIds = malloc(sizeof(*threadIds) * numThreads);

    

    for (temp = 0; temp != numThreads; temp++)
    {
        if (pthread_create(&threadIds[temp], NULL, threadLocker, (void*) &threadArgs[temp]) != 0)
            exitStatus = 1;
    }
    
    for (temp = 0; temp != numThreads; temp++)
    {
        if (pthread_join(threadIds[temp], NULL) != 0)
            exitStatus = 1;
    }

    getTime(&endTime, &exitStatus);
    long long timeElapsed, operationCount, averageOperationTime;


    operationCount = numThreads * numIterations * 3;

    timeElapsed = ((long long) endTime.tv_sec - (long long) startTime.tv_sec) * 1000000000LL + (endTime.tv_nsec - startTime.tv_nsec);
    averageOperationTime = timeElapsed / operationCount;

    char name[15] = "list";
    char none[6]  = "-none";
    char m[3] = "-m";
    char s[3] = "-s";
    char i[3] = "-i";
    char d[3] = "-d";
    char l[3] = "-l";
    char id[4] = "-id";
    char il[4] = "-il";
    char dl[4] = "-dl";
    char idl[5] = "-idl";
    if (!opt_yield)
        strcat(name, none);
    else if (opt_yield == 0b1)
        strcat(name, i);
    else if (opt_yield == 0b10)
        strcat(name, d);
    else if (opt_yield == 0b100)
        strcat(name, l);
    else if (opt_yield == 0b111)
        strcat(name, idl);
    else if (opt_yield == 0b11)
        strcat(name, id);
    else if (opt_yield == 0b101)
        strcat(name, il);
    else if (opt_yield == 0b110)
        strcat(name, dl);

    switch(syncOption)
    {
        case OPT_MUTEX:
            strcat(name, m);
            break;
        case OPT_SPIN:
            strcat(name, s);
            break;
        default:
            strcat(name, none);
            break;
    }

    fprintf(stdout, "%s,%d,%d,%d,%lld,%lld,%lld\n", name, numThreads, numIterations,
        1, operationCount, timeElapsed, averageOperationTime);
    fflush(stdout);
    for (temp = 0; temp != numThreads; temp++)
        free(elementArray[temp]);
    free(elementArray);
    return exitStatus;
}

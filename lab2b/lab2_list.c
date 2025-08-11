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
 
unsigned long long getTimeDiff(struct timespec* startTime, struct timespec* endTime)
{
    return (unsigned long long) ( (unsigned long long) (endTime->tv_sec - startTime->tv_sec) * 1000000000LL + (endTime->tv_nsec - startTime->tv_nsec));
}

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

unsigned long getHash(const char* key, char* keyLength)
{
    unsigned long hash = 5381;
    int i;

    for (i = 0; i != (int) *keyLength; i++)
        hash = ((hash << 5) + hash) + key[i]; /* hash * 33 + c */

    return hash;
}

unsigned int getListNumber(const char* key, int* numLists, char* keyLength)
{
    unsigned long hashValue = getHash(key, keyLength);
    // fprintf(stdout, "%c %d %d\n", *key, *numLists, *key % *numLists);
    hashValue %= (unsigned long) *numLists;
    return (unsigned int) hashValue;
}

void *threadLocker(void *ptr)
{
    struct threadArguments* threadArgs = (struct threadArguments*) ptr;
    int temp, listNumber;
    for (temp = 0; temp != threadArgs->numIterations; temp++)
    {
        listNumber = getListNumber(threadArgs->elements[temp].key, &threadArgs->numLists, &threadArgs->keyLength);
        switch(threadArgs->syncOption)
        {
            case OPT_NOSYNC:
                // fprintf(stdout, "%d\n", listNumber);
                SortedList_insert(&threadArgs->lists[listNumber], &threadArgs->elements[temp]);
                break;
            case OPT_MUTEX:
                getTime(&threadArgs->startTime, threadArgs->exitStatus);
                pthread_mutex_lock(&threadArgs->mutexLocks[listNumber]);
                getTime(&threadArgs->endTime, threadArgs->exitStatus);
                threadArgs->timeElapsed += getTimeDiff(&threadArgs->startTime, &threadArgs->endTime);
                threadArgs->numLocks++;
                SortedList_insert(&threadArgs->lists[listNumber], &threadArgs->elements[temp]);                
                pthread_mutex_unlock(&threadArgs->mutexLocks[listNumber]);
                break;
            case OPT_SPIN:
                getTime(&threadArgs->startTime, threadArgs->exitStatus);
                while (__sync_lock_test_and_set(&threadArgs->spinLocks[listNumber], 1)) {}
                getTime(&threadArgs->endTime, threadArgs->exitStatus);
                threadArgs->timeElapsed += getTimeDiff(&threadArgs->startTime, &threadArgs->endTime);
                threadArgs->numLocks++;
                SortedList_insert(&threadArgs->lists[listNumber], &threadArgs->elements[temp]);                
                __sync_lock_release(&threadArgs->spinLocks[listNumber]);
                break;
        }
    }

    int length;
    length = 0;
    for (temp = 0; temp != threadArgs->numLists; temp++)
    {
        switch(threadArgs->syncOption)
        {
            case OPT_NOSYNC:
                // fprintf(stdout, "%d\n", SortedList_length(&threadArgs->lists[temp]));
                length += SortedList_length(&threadArgs->lists[temp]);   
                break;
            case OPT_MUTEX:
                getTime(&threadArgs->startTime, threadArgs->exitStatus);
                pthread_mutex_lock(&threadArgs->mutexLocks[temp]);
                getTime(&threadArgs->endTime, threadArgs->exitStatus);
                threadArgs->timeElapsed += getTimeDiff(&threadArgs->startTime, &threadArgs->endTime);
                threadArgs->numLocks++;
                length += SortedList_length(&threadArgs->lists[temp]);                
                pthread_mutex_unlock(&threadArgs->mutexLocks[temp]);
                break;
            case OPT_SPIN:
                getTime(&threadArgs->startTime, threadArgs->exitStatus);
                while (__sync_lock_test_and_set(&threadArgs->spinLocks[temp], 1)) {}
                getTime(&threadArgs->endTime, threadArgs->exitStatus);
                threadArgs->timeElapsed += getTimeDiff(&threadArgs->startTime, &threadArgs->endTime);
                threadArgs->numLocks++;
                length += SortedList_length(&threadArgs->lists[temp]);                
                __sync_lock_release(&threadArgs->spinLocks[temp]);
                break;
        }
    }
    if (length < threadArgs->numIterations)
    {
        fprintf(stderr, "Less than desired amount of elements present in list. Length: %d\n", length);
        exit(2);
    }

    SortedListElement_t* elementToDelete;
    for (temp = 0; temp != threadArgs->numIterations; temp++)
    {
        listNumber = getListNumber(threadArgs->elements[temp].key, &threadArgs->numLists, &threadArgs->keyLength);
        switch(threadArgs->syncOption)
        {
            case OPT_NOSYNC:
                elementToDelete = SortedList_lookup(&threadArgs->lists[listNumber], threadArgs->elements[temp].key);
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
                getTime(&threadArgs->startTime, threadArgs->exitStatus);
                pthread_mutex_lock(&threadArgs->mutexLocks[listNumber]);
                getTime(&threadArgs->endTime, threadArgs->exitStatus);
                threadArgs->timeElapsed += getTimeDiff(&threadArgs->startTime, &threadArgs->endTime);
                threadArgs->numLocks++;
                elementToDelete = SortedList_lookup(&threadArgs->lists[listNumber], threadArgs->elements[temp].key);
                if (elementToDelete == NULL || SortedList_delete(elementToDelete) != 0)
                {
                    fprintf(stderr, "couldn't find/delete element in list.\n");
                    exit(2);
                }   
                pthread_mutex_unlock(&threadArgs->mutexLocks[listNumber]);
                break;
            case OPT_SPIN:
                getTime(&threadArgs->startTime, threadArgs->exitStatus);
                while (__sync_lock_test_and_set(&threadArgs->spinLocks[listNumber], 1)) {}
                getTime(&threadArgs->endTime, threadArgs->exitStatus);
                threadArgs->timeElapsed += getTimeDiff(&threadArgs->startTime, &threadArgs->endTime);
                threadArgs->numLocks++;
                elementToDelete = SortedList_lookup(&threadArgs->lists[listNumber], threadArgs->elements[temp].key);
                if (elementToDelete == NULL || SortedList_delete(elementToDelete) != 0)
                {
                    fprintf(stderr, "couldn't find/delete element in list.\n");
                    exit(2);
                }                   
                __sync_lock_release(&threadArgs->spinLocks[listNumber]);
                break;
        }
    }
    return NULL;
}

void setNums(int* count, int* exitStatus, void* optarg)
{
    int temp;
    temp = atoi(optarg);
    // fprintf(stdout, "%d\n", temp);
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
        {"lists",      required_argument, NULL, OPT_LISTS},
        {0,            0,                 0,    0}
    };

    struct threadArguments* threadArgs;
    int numThreads, opt, exitStatus, temp, numIterations, numLists;
    char syncOption;
    numThreads = 1;
    numIterations = 1;
    numLists = 1;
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
            case OPT_LISTS:
                setNums(&numLists, &exitStatus, optarg);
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
                fprintf(stderr, "Error: incorrect Option,\n\n"
                    "Correct Usage:\n"
                    "--threads=# (sets number of threads, default is 1)\n"
                    "--lists=# (sets number of lists to work with, default is 1)\n"
                    "--iterations=# (sets number of elements for each thread to add to list(s), default is 1)\n"
                    "--yield=[idl] (set to any combo of 'idl'; sets individual yields up for list ops insert, delete, and lookup)\n"
                    "--sync=[sm] (set to either 'm' or 's' for mutex or spin-lock synchronization\n");
                fflush(stderr);
                exitStatus = 1;
                break;
        }
    }

    // lists operations
    volatile int* spinLocks;
    pthread_mutex_t* mutexLocks;
    SortedList_t* lists;
    mutexLocks = malloc(sizeof( *mutexLocks ) * numLists);
    if ((spinLocks = malloc(sizeof( *spinLocks ) * numLists)) == NULL ||
        (mutexLocks == NULL) ||
        (lists = malloc(sizeof( *lists ) * numLists)) == NULL)
        {
            exitStatus = 1;
            fprintf(stderr, "Error allocating memory.\n");
        }
    for (temp = 0; temp != numLists; temp++)
    {
        if (pthread_mutex_init(&mutexLocks[temp], NULL) != 0)
        {
            exitStatus = 1;
            fprintf(stderr, "couldn't initalize mutex lock #%d\n", temp);
            fflush(stderr);
        }
        spinLocks[temp] = 0;
        lists[temp].next = &lists[temp];
        lists[temp].prev = &lists[temp];
        lists[temp].key = NULL;
    }
    

    // generating elements for threads
    char keyArray[257];
    int temp2;
    int keyLength;
    for (temp = 0; temp != 256; temp++)
        keyArray[temp] = temp;
    SortedListElement_t** elementArray;
    if ((elementArray = malloc(numThreads * sizeof( *elementArray ))) == NULL ||
        (threadArgs = calloc(numThreads, sizeof( *threadArgs ))) == NULL)
        {
            exitStatus = 1;
            fprintf(stderr, "Error allocating memory.\n");
            fflush(stderr);
        }
    char* tempKey;
    keyLength = 3;
    for (temp = 0; temp != numThreads; temp++)
    {
        if ((elementArray[temp] = malloc(numIterations * sizeof( **elementArray ))) == NULL)
        {
            exitStatus = 1;
            fprintf(stderr, "Error allocating memory.\n");
            fflush(stderr);
        }
        srandom(temp);
        for (temp2 = 0; temp2 != numIterations; temp2++)
        {
            srandom((temp + 1) * (temp2 + 1));
            if ((tempKey = malloc(4 * sizeof( *tempKey ))) == NULL)
            {
                exitStatus = 1;
                fprintf(stderr, "Error allocating memory.\n");
                fflush(stderr);
            }
            tempKey[0] = keyArray[random() % 256];
            tempKey[1] = keyArray[random() % 256];
            tempKey[2] = keyArray[random() % 256];
            tempKey[3] = '\0';
            // fprintf(stdout, "%s\n", tempKey);
            elementArray[temp][temp2].key = tempKey;
        }
        threadArgs[temp].numIterations = numIterations;
        threadArgs[temp].elements = elementArray[temp];
        threadArgs[temp].spinLocks = spinLocks;
        threadArgs[temp].mutexLocks = mutexLocks;
        threadArgs[temp].syncOption = syncOption;
        threadArgs[temp].lists = lists;
        threadArgs[temp].numLists = numLists;
        threadArgs[temp].keyLength = keyLength;
        threadArgs[temp].exitStatus = &exitStatus;
        threadArgs[temp].timeElapsed = 0;
        threadArgs[temp].numLocks = 0;
    }
    signal(SIGSEGV, sigsegv_handler);

    // grabbing starttime
    struct timespec startTime, endTime;
    getTime(&startTime, &exitStatus);

    pthread_t* threadIds;
    if ((threadIds = malloc(sizeof(*threadIds) * numThreads)) == NULL)
    {
            exitStatus = 1;
            fprintf(stderr, "Error allocating memory.\n");
            fflush(stderr);
    }


    for (temp = 0; temp != numThreads; temp++)
    {
        if (pthread_create(&threadIds[temp], NULL, threadLocker, (void*) &threadArgs[temp]) != 0)
            exitStatus = 1;
    }
    
    int numLocks;
    unsigned long long locksTime;
    locksTime = 0;
    numLocks = 0;
    for (temp = 0; temp != numThreads; temp++)
    {
        if (pthread_join(threadIds[temp], NULL) != 0)
            exitStatus = 1;
        numLocks += threadArgs[temp].numLocks;
        locksTime += threadArgs[temp].timeElapsed;
    }

    getTime(&endTime, &exitStatus);
    unsigned long long timeElapsed, operationCount, averageOperationTime, averageLockWait;


    operationCount = numThreads * numIterations * 3;

    timeElapsed = ((long long) endTime.tv_sec - (long long) startTime.tv_sec) * 1000000000LL + (endTime.tv_nsec - startTime.tv_nsec);
    averageOperationTime = timeElapsed / operationCount;
    if (numLocks != 0)
        averageLockWait = locksTime / numLocks;
    else
    averageLockWait = 0;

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

    fprintf(stdout, "%s,%d,%d,%d,%lld,%lld,%lld,%lld\n", name, numThreads, numIterations,
        numLists, operationCount, timeElapsed, averageOperationTime, averageLockWait);
    fflush(stdout);
    for (temp = 0; temp != numThreads; temp++)
    {
        for (temp2 = 0; temp2 != numIterations; temp2++)
            free(( char* ) elementArray[temp][temp2].key);
        free(elementArray[temp]);
    }
    free(elementArray);
    free(threadArgs);
    free(lists);
    free(( int* ) spinLocks);
    free(mutexLocks);
    free(threadIds);
    return exitStatus;
}

#ifndef LAB2_LIST_H
#define LAB2_LIST_H

#include <pthread.h>
#include <time.h>

#include "SortedList.h"

#define OPT_THREADS    0
#define OPT_ITERATIONS 1  
#define OPT_YIELD      2
#define OPT_SYNC       3
#define OPT_MUTEX      'm'
#define OPT_SPIN       's'
#define OPT_NOSYNC     'n'
#define OPT_INSERT     'i'
#define OPT_DELETE     'd'
#define OPT_LOOKUPS    'l'
#define OPT_LISTS      'k'

struct threadArguments {
    volatile int* spinLocks;
    pthread_mutex_t* mutexLocks;
    long long numIterations;
    unsigned long long timeElapsed;
    SortedListElement_t* elements;
    SortedList_t* lists;
    int* exitStatus;
    struct timespec startTime;
    struct timespec endTime;
    int numLists;
    int numLocks;
    char syncOption;
    char keyLength;
};

#endif
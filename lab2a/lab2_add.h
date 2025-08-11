#ifndef LAB2_ADD_H
#define LAB2_ADD_H

#include <pthread.h>

#define OPT_THREADS    0
#define OPT_ITERATIONS 1  
#define OPT_YIELD      2
#define OPT_SYNC       3
#define OPT_MUTEX      'm'
#define OPT_SPIN       's'
#define OPT_COMPARE    'c'

struct threadArguments {
    long long counter;
    int numIterations;
    volatile int spinLock;
    pthread_mutex_t mutexLock;
    char syncOption;
};

#endif
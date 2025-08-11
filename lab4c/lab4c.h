#ifndef LAB4A_H
#define LAB4A_H

#include <signal.h>

const int B = 4275;               // B value of the thermistor
const int R0 = 100000;            // R0 = 100k

#define OPT_SCALE 's'
#define OPT_PERIOD 'p'
#define OPT_LOG 'l'
#define OPT_ID 'i'
#define OPT_HOST 'h'

sig_atomic_t volatile run_flag = 1;

#endif
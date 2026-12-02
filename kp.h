#ifndef KP_H
#define KP_H

#include <stdio.h>

#define DEBUG

#define DATA_FILENAME   "data.txt"
#define LOG_FILENAME    "log.txt"

#define X_MIN           0.0
#define X_MAX           50.0
#define X_NORM_MIN_DEF  5.0
#define X_NORM_MAX_DEF  18.0
#define UCL_DEFAULT     62.90

#define N_MEASUREMENTS  70
#define STAT_FROM       31
#define STAT_TO         43

#define STATE_NORMAL    0
#define STATE_WARNING   1
#define STATE_ALARM     2
#define STATE_SYS_ERR   3

typedef enum {
    READ_OK = 0,
    READ_EOF,
    READ_BAD_VALUE
} ReadStatus;

typedef struct {
    double ucl;
    double x_norm_min;
    double x_norm_max;
} SystemConfig;

typedef struct {
    double average;
    double median;
    int count;
    int is_ready;
} Statistics;

ReadStatus read_double(FILE* file, double* value);
ReadStatus read_manual(double* value);

int validate_x(double x);
double calculate_q(double x);
int get_state_code(double x, double q_val, const SystemConfig* config);

const char* get_state_name(int state);
void print_state(int state);
void write_log_line(FILE* log_file, int index, double x, double q_val, int state);

Statistics compute_statistics(const double q_array[], int total_count, int from, int to);

#endif

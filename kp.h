#ifndef KP_H
#define KP_H

#include <stdio.h>
#include "stats.h"

#define DATA_FILENAME_DEF "data.txt"
#define LOG_FILENAME_DEF  "log.txt"
#define MAX_FILENAME_LEN  128

#define X_MIN             0.0
#define X_MAX             50.0
#define X_NORM_MIN_DEF    5.0
#define X_NORM_MAX_DEF    18.0
#define UCL_DEFAULT       62.90

#define STAT_FROM         31
#define STAT_TO           43

typedef enum {
    STATE_NORMAL = 0,
    STATE_WARNING,
    STATE_ALARM,
    STATE_SYS_ERR
} ProcessState;

typedef enum {
    PROG_INIT = 0,
    PROG_WORK,
    PROG_STOP
} ProgramState;

typedef enum {
    OUT_CONSOLE = 1,
    OUT_BOTH = 2,
    OUT_LOG = 3
} OutputMode;

typedef enum {
    READ_OK = 0,
    READ_EOF,
    READ_BAD_VALUE
} ReadStatus;

typedef struct {
    ReadStatus status;
    double value;
} ReadResult;

typedef struct {
    double ucl;
    double x_norm_min;
    double x_norm_max;
    char data_filename[MAX_FILENAME_LEN];
    char log_filename[MAX_FILENAME_LEN];
    OutputMode output_mode;
} SystemConfig;

void clear_input_buffer(void);
void reset_config(SystemConfig* config);

ReadResult read_double(FILE* file);
ReadStatus read_double_prompt(const char* prompt, double* out);
ReadStatus read_int_from_stdin(int* out);

int validate_x(double x);
double calculate_q(double x);
ProcessState get_state_code(double x, double q_val, const SystemConfig* config);

const char* get_state_name(ProcessState state);
const char* get_program_state_name(ProgramState state);
const char* get_output_mode_name(OutputMode mode);

void write_log_line(FILE* stream, int index, double x, double q_val, ProcessState state);
void print_measurement(FILE* log_file, OutputMode mode, int index, double x, double q_val, ProcessState state);

void show_main_menu(const SystemConfig* config, ProgramState prog_state, int q_count);
void show_program_status(const SystemConfig* config, ProgramState prog_state, int q_count);
void configure_settings(SystemConfig* config);
void run_manual_check(const SystemConfig* config);

int run_monitoring(FILE* input, const SystemConfig* config, QBuffer* q_buf);
int run_monitoring_from_file(const SystemConfig* config, QBuffer* q_buf);
void run_statistics_menu(const QBuffer* q_buf);

#endif#pragma once

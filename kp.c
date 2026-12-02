#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include "kp.h"

ReadStatus read_double(FILE* file, double* value)
{
    int res;

    if (file == NULL || value == NULL) {
        return READ_BAD_VALUE;
    }

    res = fscanf(file, "%lf", value);
    if (res == 1) {
        return READ_OK;
    }
    if (res == EOF) {
        return READ_EOF;
    }
    return READ_BAD_VALUE;
}

ReadStatus read_manual(double* value)
{
    int res;

    if (value == NULL) {
        return READ_BAD_VALUE;
    }

    res = scanf("%lf", value);
    if (res == 1) {
        return READ_OK;
    }

    while (getchar() != '\n' && !feof(stdin));
    return READ_BAD_VALUE;
}

int validate_x(double x)
{
    if (x < X_MIN || x > X_MAX) {
        return 0;
    }
    if (x >= 5.0 && x <= 18.0 && (x - 11.5 + 6.0) < 0.0) {
        return 0;
    }
    return 1;
}

double calculate_q(double x)
{
    if (x < 5.0) {
        return 3.0 * (x - 5.0) + 10.0;
    }
    if (x <= 18.0) {
        return 2.0 * sqrt(x - 11.5 + 6.0) + 45.0;
    }
    return (x - 18.0) * (x - 18.0) / 2.0 + 55.0;
}

int get_state_code(double x, double q_val, const SystemConfig* config)
{
    if (config == NULL) {
        return STATE_SYS_ERR;
    }
    if (q_val > config->ucl) {
        return STATE_ALARM;
    }
    if (x < config->x_norm_min || x > config->x_norm_max) {
        return STATE_WARNING;
    }
    return STATE_NORMAL;
}

const char* get_state_name(int state)
{
    switch (state) {
    case STATE_NORMAL:  return "НОРМА";
    case STATE_WARNING: return "ПРЕДУПРЕЖДЕНИЕ (X вне штатного режима)";
    case STATE_ALARM:   return "ТРЕВОГА (Q > UCL)";
    default:            return "ОШИБКА СИСТЕМЫ";
    }
}

void print_state(int state)
{
    printf("%s", get_state_name(state));
}

void write_log_line(FILE* log_file, int index, double x, double q_val, int state)
{
    if (log_file == NULL) {
        return;
    }
    fprintf(log_file, "[Замер %2d] X=%.2f -> Q=%.2f | Статус: %s\n",
        index, x, q_val, get_state_name(state));
}

Statistics compute_statistics(const double q_array[], int total_count, int from, int to)
{
    Statistics s = { 0.0, 0.0, 0, 0 };

    if (q_array != NULL && total_count >= from && to >= from) {
        int end = (total_count < to) ? total_count : to;
        s.count = end - from + 1;
    }
    return s;
}
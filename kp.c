#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include "kp.h"

ReadResult read_double(FILE* file)
{
    ReadResult result = { READ_BAD_VALUE, 0.0 };
    int res;

    if (file == NULL) {
        return result;
    }

    res = fscanf(file, "%lf", &result.value);
    if (res == 1) {
        result.status = READ_OK;
        return result;
    }
    if (res == EOF) {
        result.status = READ_EOF;
        return result;
    }

    result.status = READ_BAD_VALUE;
    return result;
}

ReadResult read_manual(void)
{
    ReadResult result = { READ_BAD_VALUE, 0.0 };
    int res;

    res = scanf("%lf", &result.value);
    if (res == 1) {
        result.status = READ_OK;
        return result;
    }

    while (getchar() != '\n' && !feof(stdin));
    result.status = READ_BAD_VALUE;
    return result;
}

int validate_x(double x)
{
    if (x < X_MIN || x > X_MAX) {
        return 0;
    }
    if (x >= 5.0 && x <= 18.0 && x < 5.5) {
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
        return 2.0 * sqrt(x - 5.5) + 45.0;
    }
    return (x - 18.0) * (x - 18.0) / 2.0 + 55.0;
}

int get_state_code(double x, double q_val, SystemConfig config)
{
    if (q_val > config.ucl) {
        return STATE_ALARM;
    }
    if (x < config.x_norm_min || x > config.x_norm_max) {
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

void write_log_line(FILE* log_file, int index, double x, double q_val, int state)
{
    if (log_file == NULL) {
        return;
    }
    fprintf(log_file, "[Замер %2d] X=%.2f -> Q=%.2f | Статус: %s\n",
        index, x, q_val, get_state_name(state));
}

Statistics compute_statistics(int total_count, int from, int to)
{
    Statistics s = { 0.0, 0.0, 0, 0 };
    (void)total_count;
    (void)from;
    (void)to;
    return s;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stats.h"

static int compare_doubles(const void* a, const void* b)
{
    double da = *(const double*)a;
    double db = *(const double*)b;

    if (da < db) {
        return -1;
    }
    if (da > db) {
        return 1;
    }
    return 0;
}

void free_q_buffer(QBuffer* buf)
{
    if (buf == NULL) {
        return;
    }
    free(buf->data);
    buf->data = NULL;
    buf->count = 0;
    buf->capacity = 0;
}

int append_q_value(QBuffer* buf, double value)
{
    if (buf == NULL) {
        return 0;
    }

    if (buf->count >= buf->capacity) {
        int new_cap = (buf->capacity == 0) ? 64 : buf->capacity * 2;
        double* new_data = (double*)realloc(buf->data, (size_t)new_cap * sizeof(double));
        if (new_data == NULL) {
            return 0;
        }
        buf->data = new_data;
        buf->capacity = new_cap;
    }

    buf->data[buf->count] = value;
    buf->count++;
    return 1;
}

int calculate_mean(const double* data, int count, double* out_mean)
{
    double sum = 0.0;
    int i;

    if (data == NULL || out_mean == NULL || count <= 0) {
        return 0;
    }

    for (i = 0; i < count; i++) {
        sum += data[i];
    }

    *out_mean = sum / (double)count;
    return 1;
}

int calculate_median(const double* data, int count, double* out_median)
{
    double* copy = NULL;

    if (data == NULL || out_median == NULL || count <= 0) {
        return 0;
    }

    if (count == 1) {
        *out_median = data[0];
        return 1;
    }

    copy = (double*)malloc((size_t)count * sizeof(double));
    if (copy == NULL) {
        return 0;
    }

    memcpy(copy, data, (size_t)count * sizeof(double));
    qsort(copy, (size_t)count, sizeof(double), compare_doubles);

    if (count % 2 == 1) {
        *out_median = copy[count / 2];
    }
    else {
        *out_median = (copy[count / 2 - 1] + copy[count / 2]) / 2.0;
    }

    free(copy);
    return 1;
}

Statistics compute_statistics(const double* q_values, int total_count, int from, int to)
{
    Statistics s = { 0.0, 0.0, 0, from, to, 0 };
    int actual_to;
    int start_idx;
    int slice_count;

    if (q_values == NULL || total_count <= 0 || from < 1 || to < from || from > total_count) {
        return s;
    }

    actual_to = (to > total_count) ? total_count : to;
    start_idx = from - 1;
    slice_count = actual_to - from + 1;

    s.from = from;
    s.to = actual_to;
    s.count = slice_count;

    if (calculate_mean(q_values + start_idx, slice_count, &s.average) &&
        calculate_median(q_values + start_idx, slice_count, &s.median)) {
        s.is_ready = 1;
    }

    return s;
}

void print_statistics(const Statistics* stats)
{
    if (stats == NULL) {
        return;
    }

    printf("\n--- РЕЗУЛЬТАТЫ СТАТИСТИЧЕСКОГО АНАЛИЗА ---\n");
    if (!stats->is_ready || stats->count <= 0) {
        printf("Невозможно рассчитать статистику для интервала Q[%d..%d]: недостаточно данных.\n",
            stats->from, stats->to);
        return;
    }

    printf("Интервал анализа  : Q[%d..%d]\n", stats->from, stats->to);
    printf("Количество точек  : %d\n", stats->count);
    printf("Среднее значение  : %.2f\n", stats->average);
    printf("Медиана           : %.2f\n", stats->median);
}
#ifndef STATS_H
#define STATS_H

typedef struct {
    double* data;
    int count;
    int capacity;
} QBuffer;

typedef struct {
    double average;
    double median;
    int count;
    int from;
    int to;
    int is_ready;
} Statistics;

void free_q_buffer(QBuffer* buf);
int append_q_value(QBuffer* buf, double value);
int calculate_mean(const double* data, int count, double* out_mean);
int calculate_median(const double* data, int count, double* out_median);
Statistics compute_statistics(const double* q_values, int total_count, int from, int to);
void print_statistics(const Statistics* stats);

#endif#pragma once

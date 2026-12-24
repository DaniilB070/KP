#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stats.h"

/**
 * Назначение: Функция сравнения двух чисел double для стандартной сортировки qsort().
 * Параметры:
 *   a - указатель на первый сравниваемый элемент.
 *   b - указатель на второй сравниваемый элемент.
 * Возвращает: -1, если *a < *b; 1, если *a > *b; 0, если элементы равны.
 */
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

/**
 * Назначение: Освобождает динамическую память буфера QBuffer и обнуляет его поля.
 * Параметры:
 *   buf - указатель на структуру буфера QBuffer.
 * Возвращает: ничего (void).
 */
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

/**
 * Назначение: Добавляет значение Q в конец динамического буфера с авторасширением через realloc().
 * Параметры:
 *   buf   - указатель на структуру буфера QBuffer.
 *   value - добавляемое значение показателя Q.
 * Возвращает: 1 при успешном добавлении, 0 при ошибке выделения памяти или NULL.
 */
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

/**
 * Назначение: Вычисляет среднее арифметическое элементов переданного массива.
 * Параметры:
 *   data     - указатель на массив вещественных чисел.
 *   count    - количество элементов в массиве.
 *   out_mean - указатель для записи вычисленного среднего значения.
 * Возвращает: 1 при успешном расчёте, 0 при пустом наборе или NULL.
 */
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

/**
 * Назначение: Вычисляет медиану массива через сортировку его временной копии функцией qsort().
 * Параметры:
 *   data       - указатель на массив вещественных чисел (исходный массив не изменяется).
 *   count      - количество элементов в массиве.
 *   out_median - указатель для записи вычисленной медианы.
 * Возвращает: 1 при успешном расчёте, 0 при ошибке выделения памяти, пустом наборе или NULL.
 */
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

/**
 * Назначение: Выделяет срез Q[from..to] и вычисляет его среднее арифметическое и медиану.
 * Параметры:
 *   q_values    - указатель на массив накопленных значений Q[].
 *   total_count - общее количество элементов в массиве.
 *   from        - начальный номер замера (нумерация с 1).
 *   to          - конечный номер замера (включительно).
 * Возвращает: структуру Statistics с результатами анализа и флагом готовности is_ready.
 */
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

/**
 * Назначение: Выводит в консоль результаты статистического анализа или сообщение о нехватке данных.
 * Параметры:
 *   stats - указатель на структуру Statistics.
 * Возвращает: ничего (void).
 */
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

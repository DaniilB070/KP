#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "kp.h"

void clear_input_buffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

void reset_config(SystemConfig* config)
{
    if (config == NULL) {
        return;
    }
    config->ucl = UCL_DEFAULT;
    config->x_norm_min = X_NORM_MIN_DEF;
    config->x_norm_max = X_NORM_MAX_DEF;
    snprintf(config->data_filename, MAX_FILENAME_LEN, "%s", DATA_FILENAME_DEF);
    snprintf(config->log_filename, MAX_FILENAME_LEN, "%s", LOG_FILENAME_DEF);
    config->output_mode = OUT_BOTH;
}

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

ReadStatus read_double_prompt(const char* prompt, double* out)
{
    ReadResult res;

    if (out == NULL) {
        return READ_BAD_VALUE;
    }
    if (prompt != NULL) {
        printf("%s", prompt);
    }

    res = read_double(stdin);
    if (res.status != READ_EOF) {
        clear_input_buffer();
    }
    if (res.status == READ_OK) {
        *out = res.value;
    }
    return res.status;
}

ReadStatus read_int_from_stdin(int* out)
{
    int res;
    if (out == NULL) {
        return READ_BAD_VALUE;
    }

    res = scanf("%d", out);
    if (res == 1) {
        clear_input_buffer();
        return READ_OK;
    }
    if (res == EOF) {
        return READ_EOF;
    }

    clear_input_buffer();
    return READ_BAD_VALUE;
}

int validate_x(double x)
{
    if (x < X_MIN || x > X_MAX) {
        return 0;
    }
    if (x >= 5.0 && x < 5.5) {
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

ProcessState get_state_code(double x, double q_val, const SystemConfig* config)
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

const char* get_state_name(ProcessState state)
{
    switch (state) {
    case STATE_NORMAL:  return "НОРМА";
    case STATE_WARNING: return "ПРЕДУПРЕЖДЕНИЕ (X вне штатного режима)";
    case STATE_ALARM:   return "ТРЕВОГА (Q > UCL)";
    case STATE_SYS_ERR: return "ОШИБКА СИСТЕМЫ";
    default:            return "ОШИБКА СИСТЕМЫ";
    }
}

const char* get_program_state_name(ProgramState state)
{
    switch (state) {
    case PROG_INIT: return "ИНИЦИАЛИЗАЦИЯ";
    case PROG_WORK: return "РАБОТА";
    case PROG_STOP: return "КОНЕЦ (ОСТАНОВ)";
    default:        return "НЕИЗВЕСТНО";
    }
}

const char* get_output_mode_name(OutputMode mode)
{
    switch (mode) {
    case OUT_CONSOLE: return "Только консоль";
    case OUT_BOTH:    return "Консоль + файл лога";
    case OUT_LOG:     return "Только файл лога";
    default:          return "Консоль + файл лога";
    }
}

void write_log_line(FILE* stream, int index, double x, double q_val, ProcessState state)
{
    if (stream == NULL) {
        return;
    }
    fprintf(stream, "[Замер %2d] X=%.2f -> Q=%.2f | Статус: %s\n",
        index, x, q_val, get_state_name(state));
}

void print_measurement(FILE* log_file, OutputMode mode, int index, double x, double q_val, ProcessState state)
{
    if (mode == OUT_CONSOLE || mode == OUT_BOTH) {
        write_log_line(stdout, index, x, q_val, state);
    }
    if ((mode == OUT_LOG || mode == OUT_BOTH) && log_file != NULL) {
        write_log_line(log_file, index, x, q_val, state);
    }
}

void show_main_menu(const SystemConfig* config, ProgramState prog_state, int q_count)
{
    printf("\n==========================================================\n");
    printf("     ПУЛЬТ УПРАВЛЕНИЯ МОНИТОРИНГОМ РЕАКТОРА (ВАРИАНТ 55)\n");
    printf("==========================================================\n");
    printf("Состояние программы : %s\n", get_program_state_name(prog_state));
    printf("Входной файл        : %s\n", config->data_filename);
    printf("Файл лога           : %s\n", config->log_filename);
    printf("Режим вывода        : %s\n", get_output_mode_name(config->output_mode));
    printf("Верхняя граница UCL : %.2f\n", config->ucl);
    printf("Штатный режим X     : %.1f .. %.1f %%\n",
        config->x_norm_min, config->x_norm_max);
    printf("Накоплено Q[]       : %d\n", q_count);
    printf("==========================================================\n");
    printf("1. Запустить мониторинг из файла (%s)\n", config->data_filename);
    printf("2. Потоковый мониторинг из stdin (ввод до EOF)\n");
    printf("3. Ручной ввод (проверка отдельных значений)\n");
    printf("4. Статистический анализ (среднее и медиана)\n");
    printf("5. Настройки (пороги, файлы, вывод, сброс)\n");
    printf("6. Показать текущее состояние программы\n");
    printf("7. Выход\n");
    printf("Ваш выбор: ");
}

void show_program_status(const SystemConfig* config, ProgramState prog_state, int q_count)
{
    printf("\n--- СОСТОЯНИЕ ПРОГРАММЫ ---\n");
    printf("Текущее состояние : %s\n", get_program_state_name(prog_state));
    printf("Входной файл      : %s\n", config->data_filename);
    printf("Файл лога         : %s\n", config->log_filename);
    printf("Режим вывода      : %s\n", get_output_mode_name(config->output_mode));
    printf("Порог UCL         : %.2f\n", config->ucl);
    printf("Штатный режим X   : %.1f .. %.1f %%\n",
        config->x_norm_min, config->x_norm_max);
    printf("Накоплено Q[]     : %d\n", q_count);
    printf("Интервал варианта : Q[%d..%d]\n", STAT_FROM, STAT_TO);
}

void configure_settings(SystemConfig* config)
{
    while (1) {
        int sub = 0;
        ReadStatus st;

        printf("\n--- НАСТРОЙКИ СИСТЕМЫ ---\n");
        printf("1. Изменить пороги (UCL = %.2f, X = %.1f..%.1f %%)\n",
            config->ucl, config->x_norm_min, config->x_norm_max);
        printf("2. Изменить имя входного файла (текущее: %s)\n", config->data_filename);
        printf("3. Изменить имя файла лога (текущее: %s)\n", config->log_filename);
        printf("4. Изменить режим вывода (текущий: %s)\n", get_output_mode_name(config->output_mode));
        printf("5. Сбросить настройки по умолчанию\n");
        printf("0. Назад в главное меню\n");
        printf("Ваш выбор: ");

        st = read_int_from_stdin(&sub);
        if (st == READ_EOF || sub == 0) {
            return;
        }
        if (st != READ_OK) {
            printf("Ошибка ввода. Введите номер пункта.\n");
            continue;
        }

        if (sub == 1) {
            double new_ucl = 0.0;
            double new_min = 0.0;
            double new_max = 0.0;

            printf("Текущие пороги: UCL = %.2f, X = %.1f..%.1f %%\n",
                config->ucl, config->x_norm_min, config->x_norm_max);

            if (read_double_prompt("Введите новое значение UCL (> 0): ", &new_ucl) != READ_OK ||
                read_double_prompt("Введите нижнюю границу X (0..50): ", &new_min) != READ_OK ||
                read_double_prompt("Введите верхнюю границу X (0..50): ", &new_max) != READ_OK) {
                printf("Ошибка ввода числа. Настройки не изменены.\n");
                continue;
            }

            if (new_ucl <= 0.0 ||
                new_min < X_MIN || new_max > X_MAX ||
                new_min >= new_max) {
                printf("Некорректные значения! Требуется: UCL > 0, %.0f <= X_min < X_max <= %.0f.\n",
                    X_MIN, X_MAX);
                printf("Настройки не изменены.\n");
                continue;
            }

            config->ucl = new_ucl;
            config->x_norm_min = new_min;
            config->x_norm_max = new_max;
            printf("Пороги успешно обновлены!\n");
        }
        else if (sub == 2) {
            char new_name[MAX_FILENAME_LEN];
            printf("Введите имя входного файла (или '-' для stdin): ");
            if (scanf("%127s", new_name) == 1) {
                clear_input_buffer();
                snprintf(config->data_filename, MAX_FILENAME_LEN, "%s", new_name);
                printf("Входной файл изменён на: %s\n", config->data_filename);
            }
            else {
                clear_input_buffer();
                printf("Ошибка ввода имени файла.\n");
            }
        }
        else if (sub == 3) {
            char new_log[MAX_FILENAME_LEN];
            printf("Введите имя файла лога: ");
            if (scanf("%127s", new_log) == 1) {
                clear_input_buffer();
                snprintf(config->log_filename, MAX_FILENAME_LEN, "%s", new_log);
                printf("Файл лога изменён на: %s\n", config->log_filename);
            }
            else {
                clear_input_buffer();
                printf("Ошибка ввода имени файла лога.\n");
            }
        }
        else if (sub == 4) {
            int mode_choice = 0;
            printf("Выберите режим вывода:\n");
            printf("  1. Только консоль\n");
            printf("  2. Консоль + файл лога (%s)\n", config->log_filename);
            printf("  3. Только файл лога (%s)\n", config->log_filename);
            printf("Ваш выбор: ");

            if (read_int_from_stdin(&mode_choice) == READ_OK &&
                mode_choice >= OUT_CONSOLE && mode_choice <= OUT_LOG) {
                config->output_mode = (OutputMode)mode_choice;
                printf("Режим вывода изменён: %s\n", get_output_mode_name(config->output_mode));
            }
            else {
                printf("Неверный режим вывода.\n");
            }
        }
        else if (sub == 5) {
            reset_config(config);
            printf("Настройки сброшены к значениям по умолчанию.\n");
        }
        else {
            printf("Неверный пункт меню настроек.\n");
        }
    }
}

void run_manual_check(const SystemConfig* config)
{
    printf("\n--- ПРОВЕРКА ОДНОГО ЗНАЧЕНИЯ ---\n");
    printf("Диапазон X: %.0f..%.0f %% (-1 для выхода).\n", X_MIN, X_MAX);

    while (1) {
        double x = 0.0;
        ReadStatus st = read_double_prompt("Введите X: ", &x);

        if (st == READ_EOF) {
            break;
        }
        if (st != READ_OK) {
            printf("Ошибка ввода. Введите число.\n");
            continue;
        }
        if (x == -1.0) {
            break;
        }
        if (!validate_x(x)) {
            printf("Некорректное X (вне %.0f..%.0f или ОДЗ корня X < 5.5).\n", X_MIN, X_MAX);
            continue;
        }

        double q_val = calculate_q(x);
        ProcessState state = get_state_code(x, q_val, config);

        printf("Результат: X = %.2f %% -> Q = %.2f | Состояние: %s\n\n",
            x, q_val, get_state_name(state));
    }
}

int run_monitoring(FILE* input, const SystemConfig* config, QBuffer* q_buf)
{
    FILE* log_file = NULL;
    int need_log = 0;
    int i = 0;
    int error_flag = 0;

    if (q_buf != NULL) {
        q_buf->count = 0;
    }

    if (input == NULL || config == NULL) {
        fprintf(stderr, "[СИСТЕМА] ОШИБКА: Некорректный поток или конфигурация.\n");
        printf("Состояние: %s\n", get_state_name(STATE_SYS_ERR));
        return -1;
    }

    need_log = (config->output_mode == OUT_BOTH || config->output_mode == OUT_LOG);
    if (need_log) {
        log_file = fopen(config->log_filename, "w");
        if (log_file == NULL) {
            fprintf(stderr, "[СИСТЕМА] ОШИБКА: Не удалось открыть файл лога %s.\n", config->log_filename);
            printf("Состояние: %s\n", get_state_name(STATE_SYS_ERR));
            return -1;
        }
        fprintf(log_file, "Лог мониторинга реактора (Вариант 55, UCL = %.2f)\n", config->ucl);
    }

    printf("\n[СОСТОЯНИЕ ПРОГРАММЫ] %s\n", get_program_state_name(PROG_WORK));
    printf("--- ЗАПУСК МОНИТОРИНГА ---\n");

    while (1) {
        ReadResult read_res = read_double(input);

        if (read_res.status == READ_EOF) {
            printf("[СИСТЕМА] Конец потока данных.\n");
            break;
        }

        if (read_res.status == READ_BAD_VALUE || !validate_x(read_res.value)) {
            if (read_res.status == READ_BAD_VALUE) {
                fprintf(stderr, "[Замер %d] Датчик передал некорректные (нечисловые) данные.\n", i + 1);
                if (input == stdin) {
                    clear_input_buffer();
                }
            }
            else {
                fprintf(stderr, "[Замер %d] X = %.2f вне диапазона %.0f..%.0f или ОДЗ корня (X < 5.5).\n",
                    i + 1, read_res.value, X_MIN, X_MAX);
            }
            printf("[Замер %d] Состояние: %s\n", i + 1, get_state_name(STATE_SYS_ERR));
            error_flag = 1;
            break;
        }

        double q_val = calculate_q(read_res.value);
        ProcessState state = get_state_code(read_res.value, q_val, config);

        if (q_buf != NULL && !append_q_value(q_buf, q_val)) {
            fprintf(stderr, "[СИСТЕМА] ОШИБКА: Недостаточно памяти для накопления Q[].\n");
            printf("Состояние: %s\n", get_state_name(STATE_SYS_ERR));
            error_flag = 1;
            break;
        }

        print_measurement(log_file, config->output_mode, i + 1, read_res.value, q_val, state);
        i++;
    }

    if (log_file != NULL) {
        fclose(log_file);
    }

    if (input == stdin) {
        clearerr(stdin);
    }

    if (!error_flag && i == 0) {
        fprintf(stderr, "[СИСТЕМА] Файл не содержит измерений (нет данных для обработки).\n");
        printf("Состояние: %s\n", get_state_name(STATE_SYS_ERR));
        return -1;
    }

    if (error_flag) {
        return -1;
    }

    printf("----------------------------------------------------------\n");
    if (need_log) {
        printf("Лог сохранён в файл: %s\n", config->log_filename);
    }
    printf("Итог: Собрано %d значений Q[]. Для расчёта статистики выберите пункт 4 меню.\n", i);
    return i;
}

int run_monitoring_from_file(const SystemConfig* config, QBuffer* q_buf)
{
    FILE* file = NULL;
    int processed;

    if (strcmp(config->data_filename, "-") == 0) {
        return run_monitoring(stdin, config, q_buf);
    }

    file = fopen(config->data_filename, "r");
    if (file == NULL) {
        if (q_buf != NULL) {
            q_buf->count = 0;
        }
        fprintf(stderr, "[СИСТЕМА] ОШИБКА: Датчик не отвечает (файл %s не найден).\n",
            config->data_filename);
        printf("Состояние: %s\n", get_state_name(STATE_SYS_ERR));
        return -1;
    }

    processed = run_monitoring(file, config, q_buf);
    fclose(file);
    return processed;
}

void run_statistics_menu(const QBuffer* q_buf)
{
    int sub = 0;
    int q_count = (q_buf != NULL) ? q_buf->count : 0;
    const double* q_data = (q_buf != NULL) ? q_buf->data : NULL;
    ReadStatus st;
    Statistics s;

    printf("\n--- СТАТИСТИЧЕСКИЙ АНАЛИЗ (НАКОПЛЕНО %d ЗНАЧЕНИЙ) ---\n", q_count);
    if (q_count <= 0) {
        s = compute_statistics(q_data, q_count, STAT_FROM, STAT_TO);
        print_statistics(&s);
        printf("Сначала выполните сбор данных (пункт 1 или 2 главного меню).\n");
        return;
    }

    printf("1. Интервал варианта: Q[%d..%d]\n", STAT_FROM, STAT_TO);
    printf("2. Все накопленные значения: Q[1..%d]\n", q_count);
    printf("3. Произвольный интервал Q[от..до]\n");
    printf("0. Назад\n");
    printf("Ваш выбор: ");

    st = read_int_from_stdin(&sub);
    if (st != READ_OK || sub == 0) {
        return;
    }

    if (sub == 1) {
        s = compute_statistics(q_data, q_count, STAT_FROM, STAT_TO);
        print_statistics(&s);
    }
    else if (sub == 2) {
        s = compute_statistics(q_data, q_count, 1, q_count);
        print_statistics(&s);
    }
    else if (sub == 3) {
        int from = 0;
        int to = 0;

        printf("Введите начальный номер замера (1..%d): ", q_count);
        if (read_int_from_stdin(&from) != READ_OK) {
            printf("Ошибка ввода начального номера.\n");
            return;
        }

        printf("Введите конечный номер замера (%d..%d): ", from, q_count);
        if (read_int_from_stdin(&to) != READ_OK) {
            printf("Ошибка ввода конечного номера.\n");
            return;
        }

        s = compute_statistics(q_data, q_count, from, to);
        print_statistics(&s);
    }
    else {
        printf("Неверный пункт меню статистики.\n");
    }
}
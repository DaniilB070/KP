#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "kp.h"

void print_menu(SystemConfig config)
{
    printf("\n==========================================================\n");
    printf("     ПУЛЬТ УПРАВЛЕНИЯ МОНИТОРИНГОМ РЕАКТОРА (ВАРИАНТ 55)\n");
    printf("==========================================================\n");
    printf("Текущие настройки:\n");
    printf("  Верхняя граница UCL = %.2f\n", config.ucl);
    printf("  Штатный режим X     = %.1f .. %.1f %%\n",
        config.x_norm_min, config.x_norm_max);
    printf("==========================================================\n");
    printf("1. Запустить мониторинг (имитация датчика из файла)\n");
    printf("2. Ручной ввод (проверка одного значения)\n");
    printf("3. Настроить пороги\n");
    printf("4. Выход\n");
    printf("Ваш выбор: ");
}

int main(void)
{
    SystemConfig config = { UCL_DEFAULT, X_NORM_MIN_DEF, X_NORM_MAX_DEF };

    if (setlocale(LC_ALL, ".1251") == NULL) {
        setlocale(LC_ALL, "RUS");
    }
    setlocale(LC_NUMERIC, "C");

    printf("[СОСТОЯНИЕ ПРОГРАММЫ] ИНИЦИАЛИЗАЦИЯ\n");

    while (1) {
        print_menu(config);

        int choice = 0;
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n' && !feof(stdin));
            continue;
        }
        while (getchar() != '\n' && !feof(stdin));

        if (choice == 4) {
            printf("[СОСТОЯНИЕ ПРОГРАММЫ] КОНЕЦ (ОСТАНОВ)\n");
            printf("Завершение работы пульта.\n");
            break;
        }
        else if (choice == 3) {
            printf("\n--- НАСТРОЙКА ПОРОГОВ ---\n");
            printf("Введите новое значение UCL (текущее %.2f): ", config.ucl);
            if (scanf("%lf", &config.ucl) != 1) {
                while (getchar() != '\n' && !feof(stdin));
                continue;
            }

            printf("Введите нижнюю границу штатного режима X (текущая %.1f): ", config.x_norm_min);
            if (scanf("%lf", &config.x_norm_min) != 1) {
                while (getchar() != '\n' && !feof(stdin));
                continue;
            }

            printf("Введите верхнюю границу штатного режима X (текущая %.1f): ", config.x_norm_max);
            if (scanf("%lf", &config.x_norm_max) != 1) {
                while (getchar() != '\n' && !feof(stdin));
                continue;
            }

            printf("Настройки обновлены!\n");
            while (getchar() != '\n' && !feof(stdin));
        }
        else if (choice == 2) {
            printf("\n--- ПРОВЕРКА ОДНОГО ЗНАЧЕНИЯ ---\n");
            printf("Введите X (от %.0f до %.0f; -1 для выхода): ", X_MIN, X_MAX);

            while (1) {
                ReadResult input_res = read_manual();
                if (input_res.status != READ_OK) {
                    printf("Ошибка ввода. Введите число: ");
                    continue;
                }
                if (input_res.value == -1.0) {
                    break;
                }
                if (!validate_x(input_res.value)) {
                    printf("Некорректное X (вне 0..50 или ОДЗ корня X < 5.5). Введите X: ");
                    continue;
                }

                double q_val = calculate_q(input_res.value);
                int state = get_state_code(input_res.value, q_val, config);

                printf("Результат: X = %.2f %% -> Q = %.2f | Состояние: %s\n\n",
                    input_res.value, q_val, get_state_name(state));
                printf("Введите X (-1 для выхода): ");
            }
            while (getchar() != '\n' && !feof(stdin));
        }
        else if (choice == 1) {
            printf("\n[СОСТОЯНИЕ ПРОГРАММЫ] РАБОТА\n");
            printf("--- ЗАПУСК МОНИТОРИНГА ---\n");

            FILE* file = fopen(DATA_FILENAME, "r");
            if (!file) {
                fprintf(stderr, "[СИСТЕМА] ОШИБКА: Датчик не отвечает (файл %s не найден).\n", DATA_FILENAME);
                printf("Состояние: %s\n", get_state_name(STATE_SYS_ERR));
                continue;
            }

            FILE* log_file = fopen(LOG_FILENAME, "w");
            if (!log_file) {
                fprintf(stderr, "[СИСТЕМА] ОШИБКА: Не удалось открыть файл лога %s.\n", LOG_FILENAME);
                fclose(file);
                continue;
            }

            fprintf(log_file, "Лог мониторинга реактора (Вариант 55, UCL = %.2f)\n", config.ucl);

            int i = 0;
            int error_flag = 0;

            while (i < N_MEASUREMENTS) {
                ReadResult read_res = read_double(file);

                if (read_res.status == READ_EOF) {
                    printf("[СИСТЕМА] Конец файла. Сбор данных завершён.\n");
                    break;
                }
                if (read_res.status == READ_BAD_VALUE) {
                    fprintf(stderr, "[Замер %d] Датчик передал некорректные данные.\n", i + 1);
                    printf("[Замер %d] Состояние: %s\n", i + 1, get_state_name(STATE_SYS_ERR));
                    error_flag = 1;
                    break;
                }

                if (!validate_x(read_res.value)) {
                    fprintf(stderr, "[Замер %d] X = %.2f вне диапазона 0..50 или ОДЗ корня (X < 5.5).\n",
                        i + 1, read_res.value);
                    printf("[Замер %d] Состояние: %s\n", i + 1, get_state_name(STATE_SYS_ERR));
                    error_flag = 1;
                    break;
                }

                double q_val = calculate_q(read_res.value);
                int state = get_state_code(read_res.value, q_val, config);

                printf("[Замер %2d] X=%.2f -> Q=%.2f | Статус: %s\n",
                    i + 1, read_res.value, q_val, get_state_name(state));

                write_log_line(log_file, i + 1, read_res.value, q_val, state);
                i++;
            }

            fclose(file);
            fclose(log_file);

            if (!error_flag && i > 0) {
                printf("----------------------------------------------------------\n");
                printf("Лог сохранён в файл: %s\n", LOG_FILENAME);
                Statistics s = compute_statistics(i, STAT_FROM, STAT_TO);
                printf("Итог: Собрано %d значений. Интервал статистики Q[%d..%d].\n",
                    i, STAT_FROM, STAT_TO);
                if (!s.is_ready) {
                    printf("Статистика (среднее и медиана): заглушка (этап КТ4).\n");
                }
            }
        }
        else {
            printf("Неверный пункт меню.\n");
        }
    }

    return 0;
}
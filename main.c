#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "kp.h"

void print_header(const SystemConfig* config)
{
    printf("\n==========================================================\n");
    printf("     ПУЛЬТ УПРАВЛЕНИЯ МОНИТОРИНГОМ РЕАКТОРА (ВАРИАНТ 55)\n");
    printf("==========================================================\n");
    printf("Текущие настройки:\n");
    printf("  Верхняя граница UCL = %.2f\n", config->ucl);
    printf("  Штатный режим X     = %.1f .. %.1f %%\n",
        config->x_norm_min, config->x_norm_max);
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

#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    printf("[СОСТОЯНИЕ ПРОГРАММЫ] ИНИЦИАЛИЗАЦИЯ\n");

    while (1) {
        print_header(&config);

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

            double x = 0.0;
            while (1) {
                ReadStatus status = read_manual(&x);
                if (status != READ_OK) {
                    printf("Ошибка ввода. Введите число: ");
                    continue;
                }
                if (x == -1.0) {
                    break;
                }
                if (!validate_x(x)) {
                    printf("Некорректное X (вне 0..50 или ОДЗ корня 5.0..5.5). Введите X: ");
                    continue;
                }

                double q_val = calculate_q(x);
                int state = get_state_code(x, q_val, &config);

                printf("Результат: X = %.2f %% -> Q = %.2f | Состояние: ", x, q_val);
                print_state(state);
                printf("\n\nВведите X (-1 для выхода): ");
            }
            while (getchar() != '\n' && !feof(stdin));
        }
        else if (choice == 1) {
            printf("\n[СОСТОЯНИЕ ПРОГРАММЫ] РАБОТА\n");
            printf("--- ЗАПУСК МОНИТОРИНГА ---\n");

            FILE* file = fopen(DATA_FILENAME, "r");
            if (!file) {
                fprintf(stderr, "[СИСТЕМА] ОШИБКА: Датчик не отвечает (файл %s не найден).\n", DATA_FILENAME);
                printf("Состояние: ");
                print_state(STATE_SYS_ERR);
                printf("\n");
                continue;
            }

            FILE* log_file = fopen(LOG_FILENAME, "w");
            if (!log_file) {
                fprintf(stderr, "[СИСТЕМА] ОШИБКА: Не удалось открыть файл лога %s.\n", LOG_FILENAME);
                fclose(file);
                continue;
            }

            fprintf(log_file, "Лог мониторинга реактора (Вариант 55, UCL = %.2f)\n", config.ucl);

            double q_array[N_MEASUREMENTS];
            double x = 0.0;
            int i = 0;
            int error_flag = 0;

            while (i < N_MEASUREMENTS) {
                ReadStatus status = read_double(file, &x);

                if (status == READ_EOF) {
                    printf("[СИСТЕМА] Конец файла. Сбор данных завершён.\n");
                    break;
                }
                if (status == READ_BAD_VALUE) {
                    fprintf(stderr, "[Замер %d] Датчик передал некорректные данные.\n", i + 1);
                    printf("[Замер %d] Состояние: ", i + 1);
                    print_state(STATE_SYS_ERR);
                    printf("\n");
                    error_flag = 1;
                    break;
                }

                if (!validate_x(x)) {
                    fprintf(stderr, "[Замер %d] X = %.2f вне диапазона 0..50 или ОДЗ корня.\n", i + 1, x);
                    printf("[Замер %d] Состояние: ", i + 1);
                    print_state(STATE_SYS_ERR);
                    printf("\n");
                    error_flag = 1;
                    break;
                }

                double q_val = calculate_q(x);
                q_array[i] = q_val;

                int state = get_state_code(x, q_val, &config);

                printf("[Замер %2d] ", i + 1);
#ifdef DEBUG
                printf("X=%.2f -> Q=%.2f | ", x, q_val);
#endif
                printf("Статус: ");
                print_state(state);
                printf("\n");

                write_log_line(log_file, i + 1, x, q_val, state);
                i++;
            }

            fclose(file);
            fclose(log_file);

            if (!error_flag && i > 0) {
                printf("----------------------------------------------------------\n");
                printf("Лог сохранён в файл: %s\n", LOG_FILENAME);
                Statistics s = compute_statistics(q_array, i, STAT_FROM, STAT_TO);
                printf("Итог: Собрано %d значений. Для Q[%d..%d] доступно %d значений.\n",
                    i, STAT_FROM, STAT_TO, s.count);
                if (!s.is_ready) {
                    printf("Статистика).\n");
                }
            }
        }
        else {
            printf("Неверный пункт меню.\n");
        }
    }

    return 0;
}
#include <stdio.h>
#include <locale.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "kp.h"

int main(int argc, char* argv[])
{
    SystemConfig config;
    ProgramState prog_state = PROG_INIT;
    QBuffer q_buf = { NULL, 0, 0 };
    int running = 1;

#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    setlocale(LC_ALL, ".UTF8");
    setlocale(LC_NUMERIC, "C");
    reset_config(&config);

    if (argc > 1) {
        int processed;
        prog_state = PROG_WORK;
        if (strcmp(argv[1], "--stdin") == 0 || strcmp(argv[1], "-") == 0) {
            processed = run_monitoring(stdin, &config, &q_buf);
        }
        else {
            snprintf(config.data_filename, MAX_FILENAME_LEN, "%s", argv[1]);
            processed = run_monitoring_from_file(&config, &q_buf);
        }

        if (processed > 0) {
            Statistics s = compute_statistics(q_buf.data, q_buf.count, STAT_FROM, STAT_TO);
            print_statistics(&s);
        }

        prog_state = PROG_STOP;
        printf("[СОСТОЯНИЕ ПРОГРАММЫ] %s\n", get_program_state_name(prog_state));
        free_q_buffer(&q_buf);
        return 0;
    }

    printf("[СОСТОЯНИЕ ПРОГРАММЫ] %s\n", get_program_state_name(prog_state));

    while (running) {
        int choice = 0;
        ReadStatus status;

        show_main_menu(&config, prog_state, q_buf.count);
        status = read_int_from_stdin(&choice);

        if (status == READ_EOF) {
            prog_state = PROG_STOP;
            printf("\n[СОСТОЯНИЕ ПРОГРАММЫ] %s\n", get_program_state_name(prog_state));
            break;
        }
        if (status != READ_OK) {
            printf("Ошибка ввода. Введите номер пункта меню.\n");
            continue;
        }

        switch (choice) {
        case 1:
            prog_state = PROG_WORK;
            run_monitoring_from_file(&config, &q_buf);
            break;
        case 2:
            prog_state = PROG_WORK;
            printf("Введите значения X (через пробел или Enter). Для завершения: Ctrl+Z (Windows) или Ctrl+D (Linux):\n");
            run_monitoring(stdin, &config, &q_buf);
            break;
        case 3:
            prog_state = PROG_WORK;
            run_manual_check(&config);
            break;
        case 4:
            run_statistics_menu(&q_buf);
            break;
        case 5:
            configure_settings(&config);
            break;
        case 6:
            show_program_status(&config, prog_state, q_buf.count);
            break;
        case 7:
            prog_state = PROG_STOP;
            printf("[СОСТОЯНИЕ ПРОГРАММЫ] %s\n", get_program_state_name(prog_state));
            printf("Завершение работы пульта.\n");
            running = 0;
            break;
        default:
            printf("Неверный пункт меню.\n");
            break;
        }
    }

    free_q_buffer(&q_buf);
    return 0;
}
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <string.h>
#include "reactor_head.h"

int main()
{
    system("chcp 1251 > nul");
    setlocale(LC_ALL, "");

    int choice;
    char filename[256];
    FILE* file;

    // Шапка программы при запуске
    printf("=============================================================\n");
    printf("                 МОНИТОРИНГ РЕАКТОРА\n");
    printf("            (Температура теплоносителя, вар. 37)\n");
    printf("=============================================================\n");
    printf("Назначение программы:\n");
    printf("  Программа рассчитывает показатель Q, определяет состояние\n");
    printf("  системы и ведет статистику.\n");
    printf("=============================================================\n");

    do
    {
        // Выводим меню
        printf("\n--- ГЛАВНОЕ МЕНЮ ---\n");
        printf("1. Ручной ввод (одно значение)\n");
        printf("2. Чтение из файла\n");
        printf("3. Настройки\n");
        printf("0. Выход\n");
        printf("Выберите режим: ");

        // Проверка на то, что ввели именно число для меню
        if (scanf("%d", &choice) != 1)
        {
            fprintf(stderr, "Ошибка ввода. Попробуйте снова.\n");
            while (getchar() != '\n'); // Очищаем буфер от букв
            continue;
        }

        switch (choice)
        {
        case 1: // Ручной ввод
        {
            double x, q;
            printf("\n--- РУЧНОЙ ВВОД ---\n");
            printf("Введите температуру X (от %.0f до %.0f °C): ", cur_x_min, cur_x_max);

            // Если read_x вернула 0, значит ввели не число
            if (read_x(&x) == 0)
            {
                fprintf(stderr, "ОШИБКА ВВОДА! Не удалось прочитать число.\n");
                while (getchar() != '\n');
                break;
            }

            // Считаем Q. Если функция вернула -1, выводим ошибку
            if (calc_q(x, &q) == -1)
            {
                fprintf(stderr, "ОШИБКА! Температура вне диапазона.\n");
                break;
            }

            // Выводим результат ручного расчета
            printf("Температура: %.2f °C\n", x);
            printf("Показатель Q: %.2f\n", q);
            printf("Состояние: %s\n", state_to_string(check_control(q)));
            break;
        }
        case 2: // Чтение из файла
        {
            printf("\n--- ЧТЕНИЕ ИЗ ФАЙЛА ---\n");
            printf("Введите имя файла (например, test.txt): ");
            scanf("%255s", filename);

            // Проверяем, не ввели ли дефис (это значит читаем из консоли)
            if (strcmp(filename, "-") == 0)
            {
                file = stdin; // Перенаправляем чтение на стандартный ввод
                printf("Чтение из консоли (нажмите Ctrl+Z и Enter для выхода):\n");
            }
            else
            {
                // Обычное открытие файла
                file = fopen(filename, "r");
                if (file == NULL)
                {
                    fprintf(stderr, "ОШИБКА: Не могу открыть файл '%s'!\n", filename);
                    break;
                }
            }

            // Запускаем главную функцию обработки
            process_stream(file);

            // Закрываем файл, если это был не stdin
            if (file != stdin)
            {
                fclose(file);
            }
            break;
        }
        case 3: // Настройки
            printf("\n--- НАСТРОЙКИ ---\n");
            printf("Сейчас Q0 = %.2f, допуск 8%% = %.2f, допуск 15%% = %.2f\n", cur_q0, cur_tol_8, cur_tol_15);
            printf("Границы X: [%.2f .. %.2f]\n", cur_x_min, cur_x_max);

            // Меняем Q0
            printf("Введите новый Q0 (или 0, чтобы не менять): ");
            double new_val;
            if (scanf("%lf", &new_val) == 1 && new_val != 0)
            {
                cur_q0 = new_val;
            }

            // Меняем нижнюю границу X
            printf("Введите новую нижнюю границу X (или 0): ");
            if (scanf("%lf", &new_val) == 1 && new_val != 0)
            {
                cur_x_min = new_val;
            }

            // Меняем верхнюю границу X
            printf("Введите новую верхнюю границу X (или 0): ");
            if (scanf("%lf", &new_val) == 1 && new_val != 0)
            {
                cur_x_max = new_val;
            }

            printf("Настройки обновлены!\n");
            break;
        case 0: // Выход
            printf("Выход из программы.\n");
            break;
        default: // Если ввели левое число
            fprintf(stderr, "Нет такого пункта в меню.\n");
        }
    } while (choice != 0); // Программа работает, пока не введут 0
    return 0;
}

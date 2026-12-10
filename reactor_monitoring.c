#define _CRT_SECURE_NO_WARNINGS
#include "reactor_head.h"
#include <math.h>
#include <ctype.h>

// Инициализируем глобальные переменные значениями из макросов
double cur_q0 = Q0;
double cur_tol_8 = TOL_8;
double cur_tol_15 = TOL_15;
double cur_x_min = X_MIN;
double cur_x_max = X_MAX;

// Читаем значение X с клавиатуры
int read_x(double* x)
{
    if (scanf("%lf", x) != 1 || !isfinite(*x))
    {
        return 0;
    }
    return 1;
}

// Выбираем нужную формулу для расчета Q в зависимости от X
int calc_q(double x, double* q)
{
    // Если X выходит за общие рамки, сразу возвращаем ошибку
    if (x < cur_x_min || x > cur_x_max)
    {
        return -1;
    }

    // 1-я ветка: если температура меньше 60
    if (x < X_SAFE_MIN)
    {
        *q = 2.0 * (x - X_SAFE_MIN) + 5.0;
    }
    // 2-я ветка: если температура в штатном режиме (от 60 до 100)
    else if (x >= X_SAFE_MIN && x <= X_SAFE_MAX)
    {
        *q = 0.5 * (x - X_MID) * (x - X_MID) + cur_q0;
    }
    // 3-я ветка: если температура выше 100 (тут работает логарифм)
    else
    {
        // Защита: под знаком логарифма должно быть число больше нуля
        if (x <= LOG_OFFSET)
        {
            return -1;
        }
        *q = 2.0 * log(x - LOG_OFFSET) + 60.0;
    }
    return 0;
}

// Смотрим, насколько Q отклонилось от базового значения Q0
state_t check_control(double q)
{
    // Вычисляем нижние и верхние границы для 8% и 15%
    double q_min8 = cur_q0 * (1.0 - cur_tol_8);
    double q_max8 = cur_q0 * (1.0 + cur_tol_8);
    double q_min15 = cur_q0 * (1.0 - cur_tol_15);
    double q_max15 = cur_q0 * (1.0 + cur_tol_15);

    // Если Q вписалось в 8% - это НОРМА
    if (q >= q_min8 && q <= q_max8)
    {
        return state_normal;
    }
    // Если вписалось в 15% - это ПРЕДУПРЕЖДЕНИЕ
    else if (q >= q_min15 && q <= q_max15)
    {
        return state_warning;
    }
    // Иначе - ТРЕВОГА
    else
    {
        return state_alarm;
    }
}

// Превращаем системное состояние в понятную строку для вывода
const char* state_to_string(state_t state)
{
    if (state == state_normal)
    {
        return "НОРМА";
    }
    else if (state == state_warning)
    {
        return "ПРЕДУПРЕЖДЕНИЕ";
    }
    else
    {
        return "ТРЕВОГА";
    }
}

// Читает данные из файла (или консоли) строчка за строчкой
void process_stream(FILE* f)
{
    char line[256]; // Сюда будем складывать прочитанную строку
    double x, q;
    int rec = 0; // Счетчик записей
    int errors = 0; // Счетчик ошибок

    // Переменные для статистики
    int count_below = 0; // Сколько раз Q было ниже нормы
    double sum_dev = 0.0; // Сумма отклонений
    int count_stat = 0; // Сколько записей попало в диапазон 11..34

    // Ошибки и служебные сообщения пишем в поток stderr
    fprintf(stderr, "\n--- Начало обработки ---\n");

    // Читаем файл до самого конца
    while (fgets(line, sizeof(line), f) != NULL)
    {
        rec++;

        // Пытаемся прочитать число. Если там текст - ошибка
        if (sscanf(line, "%lf", &x) != 1 || !isfinite(x))
        {
            // Если это просто пустая строка, просто пропускаем
            if (line[0] == '\n' || line[0] == '\r')
            {
                continue;
            }
            fprintf(stderr, "Запись #%02d: НЕКОРРЕКТНАЯ ЗАПИСЬ (пропущено)\n", rec);
            errors++;
            continue; // Пропускаем эту строчку и идем к следующей
        } 

        // Если calc_q вернула ошибку, значит X не подходит по диапазону
        if (calc_q(x, &q) == -1)
        {
            fprintf(stderr, "Запись #%02d: [X = %.2f] ОШИБКА ДАННЫХ\n", rec, x);
            errors++;
            continue;
        }

        // Выводим результат на экран (в основной поток stdout)
        printf("Запись #%02d: X = %6.2f °C | Q = %7.2f | Состояние: %s\n",
            rec, x, q, state_to_string(check_control(q)));

        // Собираем статистику
        if (rec >= STAT_FROM && rec <= STAT_TO)
        {
            count_stat++;

            // Если Q меньше нижней границы нормы (8%), увеличиваем счетчик
            if (q < cur_q0 * (1.0 - cur_tol_8))
            {
                count_below++;
            }
            // Накапливаем сумму отклонений
            sum_dev += fabs(q - cur_q0);
        }
    }

    // Итоговые сообщения об ошибках/завершении
    fprintf(stderr, "--- Обработка завершена. Записей: %d, ошибок: %d ---\n", rec, errors);

    // Если набралось достаточно данных для статистики, выводим ее
    if (count_stat > 0)
    {
        double avg_dev = sum_dev / count_stat; // Считаем среднее отклонение
        printf("\n=============================================================\n");
        printf("Статистический анализ (записи с %d по %d):\n", STAT_FROM, STAT_TO);
        printf("Количество значений ниже нормы: %d\n", count_below);
        printf("Среднее отклонение: %.2f\n", avg_dev);
        printf("=============================================================\n");
    }
    else
    {
        fprintf(stderr, "ВНИМАНИЕ: Недостаточно данных для статистики.\n");
    }
}
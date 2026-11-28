#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <locale.h>

#define X_MIN      20.0
#define X_MAX      160.0
#define X_SAFE_MIN 60.0
#define X_SAFE_MAX 100.0
#define X_MID      80.0
#define Q0         45.0
#define TOL_8      0.08
#define TOL_15     0.15
#define N_MEAS     50
#define STAT_FROM  11
#define STAT_TO    34
#define LOG_OFFSET 98.0

typedef enum {
    state_normal,
    state_warning,
    state_alarm
} state_t;

int read_x(double* x);
double calc_q(double x);
state_t check_control(double q);
void fill_q(double q[], int n);
void calculate_statistics(const double q[], int* count_below, double* avg_dev);

int main()
{
    setlocale(LC_ALL, "");

    double x;
    double q;
    state_t state;
    double q_array[N_MEAS] = { 0 };
    int count_below = 0;
    double avg_dev = 0.0;
    int status;

    printf("=============================================================\n");
    printf("                 МОНИТОРИНГ РЕАКТОРА\n");
    printf("            (Температура теплоносителя, вар. 37)\n");
    printf("=============================================================\n");
    printf("Назначение программы:\n");
    printf("  Программа рассчитывает показатель Q по температуре\n");
    printf("  теплоносителя X, определяет состояние системы\n");
    printf("  (НОРМА/ПРЕДУПРЕЖДЕНИЕ/ТРЕВОГА) и выполняет\n");
    printf("  статистический анализ.\n");
    printf("-------------------------------------------------------------\n");
    printf("Введите температуру X (от 20 до 160 °C): ");

    status = read_x(&x);
    
    if (status == 0)
    {
        printf("ОШИБКА ВВОДА! Не удалось прочитать число.\n");
        return 1;
    }

    printf("-------------------------------------------------------------\n");

    if (x < X_MIN || x > X_MAX)
    {
        printf("ОШИБКА ВВОДА! Температура должна быть от 20 до 160 °C.\n");
    }
    else
    {
        if (x > X_SAFE_MAX && (x - LOG_OFFSET) <= 0.0)
        {
            printf("ОШИБКА! Аргумент логарифма должен быть больше нуля.\n");
            return 1;
        }

        q = calc_q(x);

        printf("Исходные данные:\n");
        printf("Температура теплоносителя x = %.2f °C\n", x);
        printf("-------------------------------------------------------------\n");
        printf("Результаты расчета:\n");
        printf("Значение показателя q       = %.2f\n", q);
        printf("-------------------------------------------------------------\n");

        state = check_control(q);

        printf("Оперативный контроль:\n");
        printf("Допустимый диапазон (8%%): [%.2f ; %.2f]\n", Q0 * (1 - TOL_8), Q0 * (1 + TOL_8));
        printf("Текущее состояние системы : ");

        if (state == state_normal)
        {
            printf("НОРМА\n");
        }
        else if (state == state_warning)
        {
            printf("ПРЕДУПРЕЖДЕНИЕ\n");
        }
        else
        {
            printf("ТРЕВОГА\n");
        }

        fill_q(q_array, N_MEAS);
        calculate_statistics(q_array, &count_below, &avg_dev);

        printf("=============================================================\n");
        printf("Статистический анализ (Q[%d..%d]):\n", STAT_FROM, STAT_TO);
        printf("Количество значений ниже нижней границы = %d\n", count_below);
        printf("Среднее отклонение |Q - Q0|             = %.2f\n", avg_dev);
        printf("=============================================================\n");
    }
    return 0;
}

int read_x(double* x)
{
    int result = scanf("%lf", x);
    if (result == 1)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

double calc_q(double x)
{
    double q;

    if (x < X_SAFE_MIN)
    {
        q = 2.0 * (x - X_SAFE_MIN) + 5.0;
    }
    else if (x >= X_SAFE_MIN && x <= X_SAFE_MAX)
    {
        q = 0.5 * (x - X_MID) * (x - X_MID) + Q0;
    }
    else
    {
        if (x <= LOG_OFFSET)
        {
            return -1.0;
        }
        q = 2.0 * log(x - LOG_OFFSET) + 60.0;
    }
    return q;
}

state_t check_control(double q)
{
    double q_min8 = Q0 * (1.0 - TOL_8);
    double q_max8 = Q0 * (1.0 + TOL_8);
    double q_min15 = Q0 * (1.0 - TOL_15);
    double q_max15 = Q0 * (1.0 + TOL_15);

    if (q >= q_min8 && q <= q_max8)
    {
        return state_normal;
    }
    else if (q >= q_min15 && q <= q_max15)
    {
        return state_warning;
    }
    else
    {
        return state_alarm;
    }
}

void calculate_statistics(const double q[], int* count_below, double* avg_dev)
{
    int i;
    int count = 0;
    double sum = 0.0;
    double q_low = Q0 * (1.0 - TOL_8);
    *count_below = 0;
    *avg_dev = 0.0;

    for (i = STAT_FROM; i <= STAT_TO; i++)
    {
        if (q[i] < q_low)
        {
            *count_below = *count_below + 1;
        }
        sum = sum + fabs(q[i] - Q0);
        count = count + 1;
    }
    if (count > 0)
    {
        *avg_dev = sum / count;
    }
}

void fill_q(double q[], int n)
{
    int i;
    double step;

    step = (X_MAX - X_MIN) / (n - 1);
    for (i = 0; i < n; i++)
    {
        q[i] = calc_q(X_MIN + step * i);
    }
}

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <locale.h>
#define X_MIN 20.0
#define X_MAX 160.0
#define X_SAFE_MIN 60.0
#define X_SAFE_MAX 100.0
#define X_MID 80.0
#define Q0 45.0
#define TOL_8 0.08
#define TOL_15 0.15
#define N_MEAS 50
#define STAT_FROM 11
#define STAT_TO 34
#define LOG_OFFSET 98.0 

typedef enum {
    STATE_NORMAL,
    STATE_WARNING,
    STATE_ALARM
} State;

void read_X(double* x);
double calc_Q(double X);
State check_control(double Q);
void calculate_statistics(const double q[], int n, int* count_below, double* avg_dev);

int main()
{
    setlocale(LC_ALL, "");

    double X;
    double Q;
    State state;
    double q_array[N_MEAS] = { 0 };
    int count_below = 0;
    double avg_dev = 0.0;

    printf("=============================================================\n");
    printf("                 МОНИТОРИНГ РЕАКТОРА\n");
    printf("            (Температура теплоносителя, вар. 37)\n");
    printf("=============================================================\n");
    printf("Введите температуру X (от 20 до 160 °C): ");
    read_X(&X);
    printf("-------------------------------------------------------------\n");

    if (X < X_MIN || X > X_MAX)
    {
        printf("ОШИБКА ВВОДА! Температура должна быть от 20 до 160 °C.\n");
    }
    else
    {
        Q = calc_Q(X);
        printf("Исходные данные:\n");
        printf("Температура теплоносителя X = %.2f °C\n", X);
        printf("-------------------------------------------------------------\n");
        printf("Результаты расчета:\n");
        printf("Значение показателя Q       = %.2f\n", Q);
        printf("-------------------------------------------------------------\n");
        state = check_control(Q);
        printf("Оперативный контроль:\n");
        printf("Допустимый диапазон (8%%): [%.2f ; %.2f]\n", Q0 * (1 - TOL_8), Q0 * (1 + TOL_8));
        printf("Текущее состояние системы : ");

        if (state == STATE_NORMAL)
        {
            printf("НОРМА\n");
        }
        else if (state == STATE_WARNING)
        {
            printf("ПРЕДУПРЕЖДЕНИЕ\n");
        }
        else
        {
            printf("ТРЕВОГА\n");
        }
    }
    printf("=============================================================\n");
    calculate_statistics(q_array, N_MEAS, &count_below, &avg_dev);
    printf("Статистический анализ (Q[11..34]):\n");
    printf("-\n");
    printf("=============================================================\n");
    return 0;
}

void read_X(double* x)
{
    scanf("%lf", x);
}

double calc_Q(double X)
{
    double Q;
    if (X < X_SAFE_MIN)
    {
        Q = 2.0 * (X - X_SAFE_MIN) + 5.0;
    }
    else if (X >= X_SAFE_MIN && X <= X_SAFE_MAX)
    {
        Q = 0.5 * (X - X_MID) * (X - X_MID) + Q0;
    }
    else
    {
        Q = 2.0 * log(X - LOG_OFFSET) + 60.0;
    }
    return Q;
}

State check_control(double Q)
{
    double q_min8 = Q0 * (1.0 - TOL_8);
    double q_max8 = Q0 * (1.0 + TOL_8);
    double q_min15 = Q0 * (1.0 - TOL_15);
    double q_max15 = Q0 * (1.0 + TOL_15);

    if (Q >= q_min8 && Q <= q_max8)
    {
        return STATE_NORMAL;
    }
    else if (Q >= q_min15 && Q <= q_max15)
    {
        return STATE_WARNING;
    }
    else
    {
        return STATE_ALARM;
    }
}

void calculate_statistics(const double q[], int n, int* count_below, double* avg_dev)
{
    (void)q;
    (void)n;
    *count_below = 0;
    *avg_dev = 0.0;
}

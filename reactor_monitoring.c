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
const char* show(state_t state);
void manual(void);
void file_mode(void);

int main()
{
    setlocale(LC_ALL, "");

    int choice;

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
    
    do
    {
        printf("\n--- ГЛАВНОЕ МЕНЮ ---\n");
        printf("1. Ручной ввод\n");
        printf("2. Чтение из файла\n");
        printf("0. Выход\n");
        printf("Выберите режим: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Ошибка ввода. Попробуйте снова.\n");
            while (getchar() != '\n');
            continue;
        }
        switch (choice)
        {
        case 1:
            manual();
            break;
        case 2:
            file_mode();
            break;
        case 0:
            printf("Выход из программы.\n");
            break;
        default:
            printf("Неверный пункт меню.\n");
        }
    } while (choice != 0);
    return 0;
}

int read_x(double* x)
{
    if (scanf("%lf", x) != 1 || !isfinite(*x))
    {
        return 0;
    }
    return 1;
}

double calc_q(double x)
{
    double q;

    if (x < X_MIN || x > X_MAX)
    {
        return -1.0;
    }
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
    double step = (X_MAX - X_MIN) / (n - 1);

    for (i = 0; i < n; i++)
    {
        q[i] = calc_q(X_MIN + step * i);
    }
}

const char* show(state_t state)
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

void manual(void)
{
    double x, q;
    double q_array[N_MEAS] = { 0 };
    int count_below = 0;
    double avg_dev = 0.0;

    printf("\n--- РУЧНОЙ ВВОД ---\n");
    printf("Введите температуру X (от 20 до 160 °C): ");

    if (read_x(&x) == 0)
    {
        printf("ОШИБКА ВВОДА! Не удалось прочитать число.\n");
        while (getchar() != '\n');
        return;
    }

    q = calc_q(x);

    if (q == -1.0)
    {
        printf("ОШИБКА! Температура вне диапазона [20..160] или ошибка логарифма.\n");
        return;
    }

    printf("Температура: %.2f °C\n", x);
    printf("Показатель Q: %.2f\n", q);
    printf("Состояние: %s\n", show(check_control(q)));

    fill_q(q_array, N_MEAS);
    calculate_statistics(q_array, &count_below, &avg_dev);

    printf("=============================================================\n");
    printf("Статистика (Q[%d..%d]):\n", STAT_FROM, STAT_TO);
    printf("Ниже нижней границы: %d\n", count_below);
    printf("Среднее отклонение:  %.2f\n", avg_dev);
    printf("=============================================================\n");
}

void file_mode(void)
{
    FILE* file;
    double x, q;
    int rec = 1, errors = 0, i;
    char filename[256], line[256];
    double q_array[N_MEAS] = { 0 };
    int q_count = 0;

    printf("\n--- ЧТЕНИЕ ИЗ ФАЙЛА ---\n");
    printf("Введите имя файла (например, input.txt): ");
    scanf("%255s", filename);

    file = fopen(filename, "r");

    if (file == NULL)
    {
        printf("ОШИБКА: Не удалось открыть файл '%s'!\n", filename);
        return;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (sscanf(line, "%lf", &x) != 1 || !isfinite(x))
        {
            printf("Запись #%02d: НЕКОРРЕКТНАЯ ЗАПИСЬ (пропущено)\n", rec);
            errors++;
        }
        else
        {
            q = calc_q(x);
            if (q == -1.0)
            {
                printf("Запись #%02d: [X = %.2f] ОШИБКА ДАННЫХ\n", rec, x);
                errors++;
            }
            else
            {
                printf("Запись #%02d: X = %6.2f °C | Q = %7.2f | Состояние: %s\n", rec, x, q, show(check_control(q)));

                if (q_count < N_MEAS)
                {
                    q_array[q_count] = q;
                    q_count++;
                }
                else
                {
                    for (i = 0; i < N_MEAS - 1; i++)
                    {
                        q_array[i] = q_array[i + 1];
                    }
                    q_array[N_MEAS - 1] = q;
                }
            }
        }
        rec++;
    }

    fclose(file);
    printf("-------------------------------------------------------------\n");

    if (q_count > STAT_TO)
    {
        int count_below = 0;
        double avg_dev = 0.0;
        calculate_statistics(q_array, &count_below, &avg_dev);
        printf("\nСтатистика (Q[%d..%d]):\n", STAT_FROM, STAT_TO);
        printf("Ниже нижней границы: %d\n", count_below);
        printf("Среднее отклонение:  %.2f\n", avg_dev);
    }
    else
    {
        printf("\nВНИМАНИЕ: Недостаточно данных для статистики.\n");
    }

    printf("Итого записей: %d, ошибок: %d.\n", rec - 1, errors);
    printf("=============================================================\n");
}

#ifndef REACTOR_HEAD_H
#define REACTOR_HEAD_H

#include <stdio.h>

// Значения по умолчанию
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

// Перечисление возможных состояний реактора
typedef enum {
    state_normal,
    state_warning,
    state_alarm
} state_t;

// Глобальные переменные для настроек 
// При запуске они равны макросам, но в меню их можно будет изменить
extern double cur_q0;
extern double cur_tol_8;
extern double cur_tol_15;
extern double cur_x_min;
extern double cur_x_max;

// Ниже перечислены прототипы функций
// Считает показатель Q. Если температура X плохая, функция вернет -1
int calc_q(double x, double* q);
// Проверяет, попадает ли Q в норму, предупреждение или тревогу
state_t check_control(double q);
// Берет номер состояния (например, 0) и возвращает текст ("НОРМА") для вывода на экран
const char* state_to_string(state_t state);
// Читает число с клавиатуры. Возвращает 0, если ввели буквы вместо цифр
int read_x(double* x);
// Читает файл построчно и сразу считает статистику
void process_stream(FILE* f);

#endif
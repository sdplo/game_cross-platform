#include <float.h>
#include <math.h>
#include <string.h>
#include "labmath.h"
#include "rnd.h"

uint32_t rnd(void)
{
    return next_rnd();
}

double sum(const double *values, int count)
{
    double total = 0.0;
    int i;

    for (i = 0; i < count; i++) {
        total += values[i];
    }
    return total;
}

float lab_rsqrt(float x)
{
    uint32_t bits;
    float y;

    // Быстрое приближение рассчитано на положительный нормальный float.
    if (!(x >= FLT_MIN && x <= FLT_MAX)) {
        return 1.0f / sqrtf(x);
    }

    // Копируем биты без преобразования числа и без наложения указателей.
    memcpy(&bits, &x, sizeof bits);
    bits = 0x5f3759dfu - (bits >> 1);
    memcpy(&y, &bits, sizeof y);

    // Один шаг Ньютона уточняет результат.
    return y * (1.5f - (x * y * 0.5f) * y);
}

float rsqrt(float x)
{
    return lab_rsqrt(x);
}

void smooth(double *values, int count, double alpha)
{
    int i;

    // Первый элемент сохраняется, остальные обновляем слева направо.
    for (i = 1; i < count; i++) {
        values[i] = alpha * values[i] + (1.0 - alpha) * values[i - 1];
    }
}

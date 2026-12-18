/* Считаем в 64 разрядах, чтобы умножение не переполнило int.
   Формула даёт неотрицательный результат, -1 означает выход из диапазона. */
int S(int n)
{
    long long value = n;
    long long result = value * (value + 1) / 2;
    return result <= 2147483647 ? (int)result : -1;
}

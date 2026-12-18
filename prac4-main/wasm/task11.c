/* Реализации обеих функций предоставляет JavaScript. */
__attribute__((import_module("env"), import_name("prompt")))
extern double read_number(void);
__attribute__((import_module("env"), import_name("alert")))
extern void show_sum(int sum);

/* 0 — успех, 1 — отмена, 2 — переполнение суммы. */
int run(void)
{
    int sum = 0;
    for (;;) {
        double value = read_number();
        /* Отмена возвращает NaN. Проверка выполняется до приведения к int. */
        if (!(value >= -2147483648.0 && value <= 2147483647.0)) {
            return 1;
        }
        int number = (int)value;
        if (number == 0) {
            show_sum(sum);
            return 0;
        }
        long long next = (long long)sum + number;
        if (next < -2147483648LL || next > 2147483647LL) {
            return 2;
        }
        sum = (int)next;
    }
}

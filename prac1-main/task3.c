#include <stddef.h>
#include <stdio.h>

/* Структура, смещения полей которой нужно вывести. */
struct data {
    char c;
    short s;
    double d;
};

/* type — тип структуры, field — имя поля.
   #field превращает имя поля в строку для printf.
   offsetof даёт смещение поля в байтах от начала структуры. */
#define PRINT_OFFSET(type, field) \
    printf("%s: %zu\n", #field, offsetof(type, field))

int main(void)
{
    /* Для каждого поля передаём тип структуры и имя поля. */
    PRINT_OFFSET(struct data, c);
    PRINT_OFFSET(struct data, s);
    PRINT_OFFSET(struct data, d);

    return 0;
}
#include <stdio.h>

#ifdef DEMO_ERROR
#include <valgrind/memcheck.h>
#endif

/* data — адрес переменной, size — её размер в байтах. */
static void print_data(const void *data, size_t size)
{
    /* Через unsigned char можно читать память по одному байту. */
    const unsigned char *bytes = data;

    /* position — номер байта. Идём от первого байта к последнему. */
    for (size_t position = 0; position < size; position++) {
        if (position > 0) {
            /* Ставим пробел между байтами. */
            printf(" ");
        }

        /* %02x печатает байт в шестнадцатеричном виде с ведущим нулём. */
        printf("0x%02x", (unsigned int)bytes[position]);
    }

    printf("\n");
}

int main(void)
{
    /* Четыре переменные из примера. */
    short s = 127;
    int i = 0xaabbccdd;
    long long ll = 42;
    double f = 0.5;

    /* Для каждой переменной передаём её адрес и размер. */
    printf("s: ");
#ifdef DEMO_ERROR
    /* Просим Memcheck считать первый байт s недоступным. */
    VALGRIND_MAKE_MEM_NOACCESS(&s, 1);
#endif

    print_data(&s, sizeof s);

#ifdef DEMO_ERROR
    /* После показа снова помечаем этот байт как доступный. */
    VALGRIND_MAKE_MEM_DEFINED(&s, 1);
#endif

    printf("i: ");
    print_data(&i, sizeof i);

    printf("ll: ");
    print_data(&ll, sizeof ll);

    printf("f: ");
    print_data(&f, sizeof f);

    return 0;
}
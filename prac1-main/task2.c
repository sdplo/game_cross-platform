#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

/* filename — имя файла, arr — массив, size — количество чисел.
   Возвращаем 1 при успехе и 0 при ошибке. */
int save_to_file(const char *filename, const int32_t *arr, size_t size)
{
    /* Открываем файл для двоичной записи. */
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) {
        return 0;
    }

    /* i — номер числа в массиве. */
    for (size_t i = 0; i < size; i++) {
        /* Берём 32 бита числа как беззнаковое значение. */
        uint32_t value = (uint32_t)arr[i];
        unsigned char bytes[4];

        /* Сдвигаем нужный байт вправо. Маска 0xff оставляет 8 бит. */
        bytes[0] = (unsigned char)(value & 0xffu);
        bytes[1] = (unsigned char)((value >> 8) & 0xffu);
        bytes[2] = (unsigned char)((value >> 16) & 0xffu);
        bytes[3] = (unsigned char)((value >> 24) & 0xffu);

        /* Проверяем, что записались все четыре байта. */
        if (fwrite(bytes, 1, sizeof bytes, fp) != sizeof bytes) {
            fclose(fp);
            return 0;
        }
    }

    /* Ошибка записи может обнаружиться и при закрытии файла. */
    return fclose(fp) == 0;
}

/* Читаем size чисел в массив arr. Возвращаем 1 или 0. */
int load_from_file(const char *filename, int32_t *arr, size_t size)
{
    /* Открываем файл для двоичного чтения. */
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        return 0;
    }

    for (size_t i = 0; i < size; i++) {
        /* Для одного числа читаем ровно четыре байта. */
        unsigned char bytes[4];
        if (fread(bytes, 1, sizeof bytes, fp) != sizeof bytes) {
            fclose(fp);
            return 0;
        }

        /* Возвращаем байты на свои места и соединяем их через |. */
        uint32_t value = (uint32_t)bytes[0]
                       | ((uint32_t)bytes[1] << 8)
                       | ((uint32_t)bytes[2] << 16)
                       | ((uint32_t)bytes[3] << 24);

        /* Если старший бит равен 1, восстанавливаем отрицательное число.
           Например, 0xffffffff — это -1, а 0xfffffffe — это -2. */
        if (value <= INT32_MAX) {
            arr[i] = (int32_t)value;
        } else {
            arr[i] = -1 - (int32_t)(UINT32_MAX - value);
        }
    }

    return fclose(fp) == 0;
}

/* Печатаем каждое число восемью шестнадцатеричными цифрами. */
void print_array(const int32_t *arr, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        printf("%08" PRIx32 "\n", (uint32_t)arr[i]);
    }
}

int main(void)
{
    int32_t arr[] = { 0xa, 1, 2, 3, 4, 5, 6, 7 };

    /* Количество элементов — размер массива, делённый на размер элемента. */
    const size_t size = sizeof arr / sizeof arr[0];
    int32_t new_arr[sizeof arr / sizeof arr[0]];

    if (!save_to_file("data.bin", arr, size)) {
        fprintf(stderr, "Не удалось записать data.bin\n");
        return 1;
    }

    if (!load_from_file("data.bin", new_arr, size)) {
        fprintf(stderr, "Не удалось прочитать data.bin\n");
        return 1;
    }

    print_array(new_arr, size);
    return 0;
}
//Арифметическое сжатие

#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <time.h>
const unsigned int CODE_MAX = 65535;
typedef struct {
    unsigned char ch; //символ
    unsigned int chastota; //частота символа в тексте
    unsigned int left; //левая граница подынтервала
    unsigned int right; //правая граница подынтервала
} Arifm;
const unsigned int CODE_HALF = CODE_MAX / 2 + 1; //середина интервала
const unsigned int QTR1 = CODE_HALF / 2;
const unsigned int QTR3 = QTR1 * 3;
const int ALPHABET = 256;
Arifm table[ALPHABET]; //таблица символов с их интервалами
unsigned int chastota[ALPHABET]; //массив частот
unsigned int sum_chastots = 0; //сумма всех частот
int table_size = 0; //количество уникальных символов
size_t lenght = 0; //длина начального текста

unsigned char out_byte = 0; //для битов перед записью байта
int out_count = 0;

unsigned char in_byte = 0; //для битов из входных данных
int in_count = 0;

void pobit_save(FILE* f, int b) { //накопление битов в байте, запись при заполнении
    out_byte = (out_byte << 1) | b;
    out_count = out_count + 1;
    if (out_count >= 8) {
        fputc(out_byte, f);
        out_byte = 0;
        out_count = 0;
    }
}

void flush_bits(FILE* f) { //дозапись оставшихся битов в конце кодирования
    if (out_count) {
        out_byte = out_byte << (8 - out_count);
        fputc(out_byte, f);
    }
}

int pobit_read(FILE* f) { //чтение битов из входных данных
    if (in_count == 0) {
        int c = fgetc(f);
        if (c == EOF) return 0;
        in_byte = (unsigned char)c;
        in_count = 8;
    }
    int bit = (in_byte >> 7) & 1;
    in_byte = in_byte << 1;
    in_count = in_count -1;
    return bit;
}

void count_chastota() { //подсчет частот и построение таблицы интервалов
    FILE* f = NULL;

    if (fopen_s(&f, "test.txt", "rb") != 0)
    {
        printf_s("Ошибка открытия файла\n");
        return;
    }

    int c;
    while ((c = fgetc(f)) != EOF) {
        chastota[c]++;
        lenght++;
    }
    fclose(f);
    //подсчет частот всех байтов в файле
    unsigned int acc = 0;
    for (int i = 0; i < ALPHABET; i++) {
        if (chastota[i]) {
            table[table_size].ch = (unsigned char)i;
            table[table_size].chastota = chastota[i];
            table[table_size].left = acc;
            acc += chastota[i];
            table[table_size].right = acc;
            table_size++;
        }
    }
    sum_chastots = acc;
}
//построение таблицы символов с их интервалами
void save_table(FILE* f) { //сохранение данных в начало сжатого файла
    fwrite(&lenght, sizeof(lenght), 1, f);
    fwrite(&table_size, sizeof(table_size), 1, f);
    for (int i = 0; i < table_size; i++) {
        fputc(table[i].ch, f);
        fwrite(&table[i].chastota, sizeof(unsigned int), 1, f);
    }
}

void load_table(FILE* f) { //восстановление таблицы символов из заголовка сжатого файла
    fread(&lenght, sizeof(lenght), 1, f);
    fread(&table_size, sizeof(table_size), 1, f);

    unsigned int acc = 0;
    for (int i = 0; i < table_size; i++) {
        table[i].ch = fgetc(f);
        fread(&table[i].chastota, sizeof(unsigned int), 1, f);
        table[i].left = acc;
        acc += table[i].chastota;
        table[i].right = acc;
    }
    sum_chastots = acc;
}

void coding() {//функция кодирования
    count_chastota();//подсчет частот и построение таблицы

    FILE* in = NULL;
    FILE* out = NULL;

    if (fopen_s(&in, "test.txt", "rb") != 0 || fopen_s(&out, "coded.txt", "wb") != 0) {
        printf_s("Ошибка открытия файла\n");
        return;
    }

    save_table(out);//сохранение таблицы в выходной файл

    unsigned int l = 0, r = CODE_MAX; //текущий интервал
    int p = 0;
    int c;

    while ((c = fgetc(in)) != EOF) {
        int i = 0;
        while (table[i].ch != (unsigned char)c) i++;

        unsigned int range = r - l + 1; //ширина текущего интервала
        r = l + (range * table[i].right) / sum_chastots - 1;
        l = l + (range * table[i].left) / sum_chastots;

        while (1) {
            if (r < CODE_HALF) {
                pobit_save(out, 0);
                while (p--) pobit_save(out, 1);
                p = 0;
            }
            else if (l >= CODE_HALF) {
                pobit_save(out, 1);
                while (p--) pobit_save(out, 0);
                p = 0;
                l -= CODE_HALF;
                r -= CODE_HALF;
            }
            else if (l >= QTR1 && r < QTR3) {
                p++;
                l -= QTR1;
                r -= QTR1;
            }
            else break;

            l <<= 1;
            r = (r << 1) | 1;
        }
    }

    p++;
    if (l < QTR1) {
        pobit_save(out, 0);
        while (p--) pobit_save(out, 1);
    }
    else {
        pobit_save(out, 1);
        while (p--) pobit_save(out, 0);
    }

    flush_bits(out);
    fclose(in);
    fclose(out);
}

void decoding() {//функция декодирования
    FILE* in = NULL;
    FILE* out = NULL;

    if (fopen_s(&in, "coded.txt", "rb") != 0 || fopen_s(&out, "decoded.txt", "wb") != 0) {
        printf_s("Ошибка открытия файла\n");
        return;
    }

    load_table(in);//загрузка таблицы символов из заголовка

    unsigned int l = 0, r = CODE_MAX, value = 0;
    for (int i = 0; i < 16; i++)
        value = (value << 1) | pobit_read(in);

    for (size_t k = 0; k < lenght; k++) {
        unsigned int range = r - l + 1;
        unsigned int f = ((value - l + 1) * sum_chastots - 1) / range;

        int i = 0;
        while (table[i].right <= f) i++;

        fputc(table[i].ch, out);

        r = l + (range * table[i].right) / sum_chastots - 1;
        l = l + (range * table[i].left) / sum_chastots;

        while (1) {
            if (r < CODE_HALF) {}
            else if (l >= CODE_HALF) {
                value -= CODE_HALF;
                l -= CODE_HALF;
                r -= CODE_HALF;
            }
            else if (l >= QTR1 && r < QTR3) {
                value -= QTR1;
                l -= QTR1;
                r -= QTR1;
            }
            else break;

            l <<= 1;
            r = (r << 1) | 1;
            value = (value << 1) | pobit_read(in);
        }
    }

    fclose(in);
    fclose(out);
}
int files_equal(const char* a, const char* b) //сравнения файлов(удостовериться, что декодирование дало исходный результат)
{
    FILE* f1 = NULL;
    FILE* f2 = NULL;

    if (fopen_s(&f1, a, "rb") != 0 || fopen_s(&f2, b, "rb") != 0)
    {
        return 0;
    }

    int x, y;
    while ((x = fgetc(f1)) != EOF && (y = fgetc(f2)) != EOF)
    {
        if (x != y)
        {
            fclose(f1); fclose(f2);
            return 0;
        }
    }

    fclose(f1);
    fclose(f2);
    return 1;
}

int main() {
    setlocale(LC_ALL, "Rus");

    int rejim;
    printf_s("Выберите режим:\n1 — Кодирование\n2 — Декодирование\n ");
    scanf_s("%d", &rejim);

    clock_t t = clock();

    if (rejim == 1) {
        coding();
        FILE* in = NULL, * out = NULL;
        if (fopen_s(&in, "test.txt", "rb") == 0 && fopen_s(&out, "coded.txt", "rb") == 0) {
            fseek(in, 0, SEEK_END);
            fseek(out, 0, SEEK_END);
            long Size1 = ftell(in);
            long Size2 = ftell(out);
            fclose(in); fclose(out);
            printf("Степень сжатия: %.3f\n", (double)Size2 / (double)Size1);
        }
        else {
            printf("Не удалось открыть файл\n");
        }
    }
    else if (rejim == 2) {
        decoding();

        if (files_equal("test.txt", "decoded.txt"))
            printf_s("Файлы совпадают\n");
        else
            printf_s("Файлы не совпадают\n");
    }
    else {
        printf_s("Неверный режим\n");
        return 1;
    }

    float cl = (double)(clock() - t) / CLOCKS_PER_SEC;
    printf_s("Время: %f сек\n", cl);
    return 0;
}
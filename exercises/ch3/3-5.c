/*
Exercise 3-5. Write the function itob(n,s,b) that converts the integer n into a base b character representation in the string s. In particular, itob(n,s,16) formats n as a hexadecimal integer in s.
*/

#include <stdio.h>
#include <limits.h>

#define STR_BUFFER_SIZE 64
#define BASE_DIGITS "0123456789abcdefghijklmnopqrstuvwxyz"

void reverse(char *str)
{
    int length = 0;

    while (str[length] != '\0')
    {
        length++;
    }

    for (int i = 0, j = length - 1; i < j; i++, j--)
    {
        char temp = str[i];
        str[i] = str[j];
        str[j] = temp;
    }
}

void itob(int number, char *str, int base)
{
    int sign = number;
    int index = 0;

    if (base < 2 || base > 36)
    {
        str[0] = '\0';
        return;
    }

    do
    {
        int digit = number % base;

        if (digit < 0)
        {
            digit = -digit;
        }

        str[index] = BASE_DIGITS[digit];
        index++;

        number /= base;
    } while (number != 0);

    if (sign < 0)
    {
        str[index] = '-';
        index++;
    }

    str[index] = '\0';
    reverse(str);
}

int main(int argc, char **argv)
{
    char buffer[STR_BUFFER_SIZE];
    int numbers[] = {0, 255, -255, INT_MAX, INT_MIN};
    int bases[] = {2, 8, 10, 16, 36};

    for (int i = 0; i < (int)(sizeof(numbers) / sizeof(numbers[0])); i++)
    {
        for (int j = 0; j < (int)(sizeof(bases) / sizeof(bases[0])); j++)
        {
            itob(numbers[i], buffer, bases[j]);
            printf("itob : '%d' base '%d' -> '%s'\n", numbers[i], bases[j], buffer);
        }

        printf("\n");
    }

    return 0;
}

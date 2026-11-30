/*
Exercise 3-6. Write a version of itoa that accepts three arguments instead of two. The third argument is a minimum field width; the converted number must be padded with blanks on the left if necessary to make it wide enough.
*/

#include <stdio.h>
#include <limits.h>

#define STR_BUFFER_SIZE 64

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

void itoa(int number, char *str, int width)
{
    int sign = number;
    int index = 0;

    do
    {
        int digit = number % 10;

        if (digit < 0)
        {
            digit = -digit;
        }

        str[index] = (char)(digit + '0');
        index++;

        number /= 10;
    } while (number != 0);

    if (sign < 0)
    {
        str[index] = '-';
        index++;
    }

    while (index < width && index < STR_BUFFER_SIZE - 1)
    {
        str[index] = ' ';
        index++;
    }

    str[index] = '\0';
    reverse(str);
}

int main(int argc, char **argv)
{
    char buffer[STR_BUFFER_SIZE];
    int numbers[] = {0, 42, -42, INT_MAX, INT_MIN};
    int width = 8;

    for (int i = 0; i < (int)(sizeof(numbers) / sizeof(numbers[0])); i++)
    {
        itoa(numbers[i], buffer, width);
        printf("itoa : '%d' width '%d' -> '%s'\n", numbers[i], width, buffer);
    }

    return 0;
}

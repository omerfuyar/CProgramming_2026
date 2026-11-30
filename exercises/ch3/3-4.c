/*
Exercise 3-4. In a two's complement number representation, our version of itoa does not handle the largest negative number, that is, the value of n equal to -(2wordsize-1). Explain why not. Modify it to print that value correctly, regardless of the machine on which it runs.

Answer: itoa makes n positive with n = -n, but in two's complement the largest negative number has no positive counterpart, -INT_MIN overflows and stays negative. So n % 10 gives a negative digit. The fix keeps n negative and takes the absolute value of each remainder instead.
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

void itoa(int number, char *str)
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

    str[index] = '\0';
    reverse(str);
}

int main(int argc, char **argv)
{
    char buffer[STR_BUFFER_SIZE];
    int numbers[] = {0, 42, -42, INT_MAX, INT_MIN};

    for (int i = 0; i < (int)(sizeof(numbers) / sizeof(numbers[0])); i++)
    {
        itoa(numbers[i], buffer);
        printf("itoa : '%d' -> '%s'\n", numbers[i], buffer);
    }

    return 0;
}

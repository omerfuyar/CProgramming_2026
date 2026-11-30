/*
Exercise 5-6. Rewrite appropriate programs from earlier chapters and exercises with pointers instead of array indexing. Good possibilities include getline (Chapters 1 and 4), atoi, itoa, and their variants (Chapters 2, 3, and 4), reverse (Chapter 3), and strindex and getop (Chapter 4).
*/

#include <stdio.h>

#define MAX_LINE 1000
#define STR_BUFFER_SIZE 64
#define STR_PATTERN "ould"

int mygetline(char *line, int maxLine)
{
    char *start = line;
    int c = 0;

    while (line - start < maxLine - 1 && (c = getchar()) != EOF && c != '\n')
    {
        *line++ = (char)c;
    }

    if (c == '\n')
    {
        *line++ = (char)c;
    }

    *line = '\0';
    return (int)(line - start);
}

int isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n';
}

int atoi(const char *str)
{
    int result = 0;
    int sign = 1;

    while (isSpace(*str))
    {
        str++;
    }

    if (*str == '-' || *str == '+')
    {
        sign = (*str == '-') ? -1 : 1;
        str++;
    }

    while (*str >= '0' && *str <= '9')
    {
        result = result * 10 - (*str - '0');
        str++;
    }

    return (sign < 0) ? result : -result;
}

void reverse(char *str)
{
    char *end = str;

    if (*str == '\0')
    {
        return;
    }

    while (*end != '\0')
    {
        end++;
    }

    end--;

    while (str < end)
    {
        char temp = *str;
        *str++ = *end;
        *end-- = temp;
    }
}

void itoa(int number, char *str)
{
    char *start = str;
    int sign = number;

    do
    {
        int digit = number % 10;

        if (digit < 0)
        {
            digit = -digit;
        }

        *str++ = (char)(digit + '0');

        number /= 10;
    } while (number != 0);

    if (sign < 0)
    {
        *str++ = '-';
    }

    *str = '\0';
    reverse(start);
}

int strindex(const char *source, const char *pattern)
{
    for (const char *start = source; *start != '\0'; start++)
    {
        const char *s = start;
        const char *p = pattern;

        while (*p != '\0' && *s == *p)
        {
            s++;
            p++;
        }

        if (p > pattern && *p == '\0')
        {
            return (int)(start - source);
        }
    }

    return -1;
}

int main(int argc, char **argv)
{
    char line[MAX_LINE];
    char buffer[STR_BUFFER_SIZE];

    int length;

    while ((length = mygetline(line, MAX_LINE)) > 0)
    {
        if (*(line + length - 1) == '\n')
        {
            *(line + length - 1) = '\0';
        }

        int number = atoi(line);
        int index = strindex(line, STR_PATTERN);

        itoa(number, buffer);
        reverse(line);

        printf("atoi -> itoa : '%s'\n", buffer);
        printf("index of '%s' : '%d'\n", STR_PATTERN, index);
        printf("reversed : '%s'\n\n", line);
    }

    return 0;
}

/*
Exercise 5-4. Write the function strend(s, t), which returns 1 if the string t occurs at the end of the string s, and zero otherwise.
*/

#include <stdio.h>

int strend(const char *str, const char *end)
{
    const char *strStart = str;
    const char *endStart = end;

    while (*str != '\0')
    {
        str++;
    }

    while (*end != '\0')
    {
        end++;
    }

    while (str > strStart && end > endStart && *str == *end)
    {
        str--;
        end--;
    }

    return end == endStart && *str == *end;
}

int main(int argc, char **argv)
{
    const char *str = "programming method";
    const char *ends[] = {"method", "d", "", "programming", "programming method", "c programming method"};

    for (int i = 0; i < (int)(sizeof(ends) / sizeof(ends[0])); i++)
    {
        printf("'%s' ends with '%s' : '%d'\n", str, ends[i], strend(str, ends[i]));
    }

    return 0;
}

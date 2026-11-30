/*
Exercise 5-5. Write versions of the library functions strncpy, strncat, and strncmp, which operate on at most the first n characters of their argument strings. For example, strncpy(s, t, n) copies at most n characters of t to s. Full descriptions are in Appendix B.
*/

#include <stdio.h>

#define STR_BUFFER_SIZE 64

char *strNCopy(char *dest, const char *source, int n)
{
    char *start = dest;

    while (n > 0 && *source != '\0')
    {
        *dest++ = *source++;
        n--;
    }

    while (n > 0)
    {
        *dest++ = '\0';
        n--;
    }

    return start;
}

char *strNConcat(char *dest, const char *source, int n)
{
    char *start = dest;

    while (*dest != '\0')
    {
        dest++;
    }

    while (n > 0 && *source != '\0')
    {
        *dest++ = *source++;
        n--;
    }

    *dest = '\0';

    return start;
}

int strNCompare(const char *strA, const char *strB, int n)
{
    while (n > 0 && *strA != '\0' && *strA == *strB)
    {
        strA++;
        strB++;
        n--;
    }

    if (n == 0)
    {
        return 0;
    }

    return (unsigned char)*strA - (unsigned char)*strB;
}

int main(int argc, char **argv)
{
    char buffer[STR_BUFFER_SIZE] = {0};

    strNCopy(buffer, "programming", 7);
    printf("strNCopy 'programming' 7 : '%s'\n", buffer);

    strNConcat(buffer, " method of c", 7);
    printf("strNConcat ' method of c' 7 : '%s'\n", buffer);

    printf("strNCompare 'program' 'progress' 5 : '%d'\n", strNCompare("program", "progress", 5));
    printf("strNCompare 'program' 'progress' 6 : '%d'\n", strNCompare("program", "progress", 6));
    printf("strNCompare 'abc' 'abc' 10 : '%d'\n", strNCompare("abc", "abc", 10));
    printf("strNCompare 'abc' 'abcd' 10 : '%d'\n", strNCompare("abc", "abcd", 10));

    return 0;
}

/*
Exercise 5-3. Write a pointer version of the function strcat that we showed in Chapter 2: strcat(s, t) copies the string t to the end of s.
*/

#include <stdio.h>

#define STR_BUFFER_SIZE 64

void strConcat(char *dest, const char *source)
{
    while (*dest != '\0')
    {
        dest++;
    }

    while ((*dest = *source) != '\0')
    {
        dest++;
        source++;
    }
}

int main(int argc, char **argv)
{
    char buffer[STR_BUFFER_SIZE] = "Hello, ";
    const char *source = "world!";

    printf("before : '%s'\n", buffer);
    strConcat(buffer, source);
    printf("after : '%s'\n", buffer);

    return 0;
}

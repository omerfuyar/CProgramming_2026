/*
Exercise 4-7. Write a routine ungets(s) that will push back an entire string onto the input. Should ungets know about buf and bufp, or should it just use ungetch?

Answer: ungets should just use ungetch. ungetch already checks for overflow and manages buf and bufp, so ungets stays independent of how the buffer is stored. It pushes the string from the end so getch reads it back in the original order.
*/

#include <stdio.h>

#define BUFFER_SIZE 100
#define STR_BUFFER_SIZE 256

char buf[BUFFER_SIZE];
int bufp = 0;

int getch(void)
{
    return (bufp > 0) ? buf[--bufp] : getchar();
}

void ungetch(int c)
{
    if (bufp >= BUFFER_SIZE)
    {
        printf("ungetch: too many characters\n");
    }
    else
    {
        buf[bufp++] = (char)c;
    }
}

void ungets(const char *str)
{
    int length = 0;

    while (str[length] != '\0')
    {
        length++;
    }

    while (length > 0)
    {
        length--;
        ungetch(str[length]);
    }
}

int main()
{
    char line[STR_BUFFER_SIZE];
    int index = 0;
    int c;

    ungets("world!\n");
    ungets("Hello, ");

    while (index < STR_BUFFER_SIZE - 1 && (c = getch()) != EOF && c != '\n')
    {
        line[index] = (char)c;
        index++;
    }

    line[index] = '\0';

    printf("read back : '%s'\n", line);

    return 0;
}

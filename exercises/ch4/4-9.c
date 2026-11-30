/*
Exercise 4-9. Our getch and ungetch do not handle a pushed-back EOF correctly. Decide what their properties ought to be if an EOF is pushed back, then implement your design.

Answer: buf is a char array, so a pushed-back EOF is stored as (char)-1. If char is unsigned it comes back as 255, if signed it can't be told apart from the character 0xFF. A pushed-back EOF should come back from getch as EOF, like any other pushed-back character, so buf is changed to an int array.
*/

#include <stdio.h>

#define BUFFER_SIZE 100
#define STR_BUFFER_SIZE 256

int buf[BUFFER_SIZE];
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
        buf[bufp++] = c;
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

    ungetch(EOF);
    ungets("text before the pushed back EOF");

    while (index < STR_BUFFER_SIZE - 1 && (c = getch()) != EOF)
    {
        line[index] = (char)c;
        index++;
    }

    line[index] = '\0';

    printf("read until EOF : '%s'\n", line);

    return 0;
}

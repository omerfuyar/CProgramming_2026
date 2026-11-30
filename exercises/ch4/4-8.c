/*
Exercise 4-8. Suppose that there will never be more than one character of pushback. Modify getch and ungetch accordingly.
*/

#include <stdio.h>

char buf = 0;

int getch(void)
{
    if (buf != 0)
    {
        char c = buf;
        buf = 0;
        return c;
    }

    return getchar();
}

void ungetch(int c)
{
    if (buf != 0)
    {
        printf("ungetch: too many characters\n");
    }
    else
    {
        buf = (char)c;
    }
}

int isDigit(int c)
{
    return c >= '0' && c <= '9';
}

int getNumber(void)
{
    int result = 0;
    int c;

    while (isDigit(c = getch()))
    {
        result = result * 10 + (c - '0');
    }

    if (c != EOF)
    {
        ungetch(c);
    }

    return result;
}

int main()
{
    int c;

    while ((c = getch()) != EOF)
    {
        if (isDigit(c))
        {
            ungetch(c);
            printf("number : '%d'\n", getNumber());
        }
    }

    return 0;
}

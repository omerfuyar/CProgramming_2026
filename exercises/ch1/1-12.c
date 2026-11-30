/*
Exercise 1-12. Write a program that prints its input one word per line.
*/

#include <stdio.h>

int main(int argc, char **argv)
{
    int c, ws;

    ws = 0;

    while ((c = getchar()) != EOF)
    {
        switch (c)
        {
        case ' ':
        case '\t':
        case '\n':
            if (ws == 1)
            {
                putchar('\n');
            }
            ws = 0;
            break;
        default:
            ws = 1;
            putchar(c);
            break;
        }
    }

    if (ws == 1)
    {
        putchar('\n');
    }

    return 0;
}

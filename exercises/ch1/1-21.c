/*
Exercise 1-21. Write a program entab that replaces strings of blanks by the minimum number of tabs and blanks to achieve the same spacing. Use the same tab stops as for detab. When either a tab or a single blank would suffice to reach a tab stop, which should be given preference?

Answer: the single blank. A tab only saves space when it replaces two or more blanks, and a blank keeps the same spacing even if the tab stops change.
*/

#include <stdio.h>

#define MAX_LINE 256 /* maximum input line length */
#define TAB_COLUMN 4

int mygetline(char line[], int maxline);
void entab(char *buf, int bufLen, const char *str, int len);

/* print the longest input line */
int main()
{
    int len;                  /* current line length */
    char line[MAX_LINE];      /* current input line */
    char lineEntab[MAX_LINE]; /* current input line */

    while ((len = mygetline(line, MAX_LINE)) >= 0)
    {
        entab(lineEntab, MAX_LINE, line, len);
        printf("entab : '%s'\n", lineEntab);
    }

    return 0;
}

/* getline: read a line into line, return length */
int mygetline(char line[], int maxline)
{
    int c = EOF;
    int i = 0;

    if (maxline <= 0)
        return 0;

    while (i < maxline - 1 &&
           (c = getchar()) != EOF &&
           c != '\n')
    {
        line[i++] = (char)c;
    }

    line[i] = '\0';

    if (c == EOF && i == 0)
        return -1;

    return i;
}

void entab(char *buf, int bufLen, const char *str, int len)
{
    int readHead = 0;
    int writeHead = 0;
    int column = 0;
    int blanks = 0;

    while (readHead < len && writeHead < bufLen - 1)
    {
        if (str[readHead] == ' ')
        {
            blanks++;
            column++;

            if (column % TAB_COLUMN == 0)
            {
                buf[writeHead] = blanks > 1 ? '\t' : ' ';
                writeHead++;
                blanks = 0;
            }
        }
        else
        {
            while (blanks > 0 && writeHead < bufLen - 1)
            {
                buf[writeHead] = ' ';
                writeHead++;
                blanks--;
            }

            if (writeHead >= bufLen - 1)
            {
                break;
            }

            if (str[readHead] == '\t')
            {
                column += TAB_COLUMN - (column % TAB_COLUMN);
            }
            else
            {
                column++;
            }

            buf[writeHead] = str[readHead];
            writeHead++;
        }

        readHead++;
    }

    while (blanks > 0 && writeHead < bufLen - 1)
    {
        buf[writeHead] = ' ';
        writeHead++;
        blanks--;
    }

    buf[writeHead] = '\0';
}

/*
Exercise 1-22. Write a program to "fold" long input lines into two or more shorter lines after the last non-blank character that occurs before the n-th column of input. Make sure your program does something intelligent with very long lines, and if there are no blanks or tabs before the specified column.
*/

#include <stdio.h>

#define MAX_LINE 256 /* maximum input line length */
#define COLUMN_LEN 8

int mygetline(char line[], int maxline);
int isBlank(char c);
int takeBreakXd(const char *str, int len);

/* print the longest input line */
int main()
{
    int len;             /* current line length */
    char line[MAX_LINE]; /* current input line */

    while ((len = mygetline(line, MAX_LINE)) >= 0)
    {
        int readHead = 0;

        do
        {
            int breakLen = takeBreakXd(line + readHead, len - readHead);
            printf("'%.*s'\n", breakLen, line + readHead);
            readHead += breakLen;

            while (readHead < len && isBlank(line[readHead]))
            {
                readHead++;
            }
        } while (readHead < len);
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

int isBlank(char c)
{
    return c == ' ' || c == '\t';
}

int takeBreakXd(const char *str, int len)
{
    if (len <= COLUMN_LEN)
    {
        return len;
    }

    for (int i = COLUMN_LEN; i > 0; i--)
    {
        if (isBlank(str[i]) && !isBlank(str[i - 1]))
        {
            return i;
        }
    }

    return COLUMN_LEN;
}

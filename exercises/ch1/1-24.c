/*
Exercise 1-24. Write a program to check a C program for rudimentary syntax errors like unbalanced parentheses, brackets and braces. Don't forget about quotes, both single and double, escape sequences, and comments. (This pro- gram is hard if you do it in full generality.)
*/

#include <stdio.h>

#define BUFFER_LEN (64 * 1024)
#define STACK_CAPACITY 256

int checkSyntax(const char *input, int inputLen);

int main(int argc, char **argv)
{
    char inBuffer[BUFFER_LEN];

    int inLen = (int)fread(inBuffer, sizeof(char), BUFFER_LEN, stdin);
    int errorCount = checkSyntax(inBuffer, inLen);

    if (errorCount < 0)
    {
        printf("too many nested brackets\n");
        return 1;
    }

    printf("%d error(s) found\n", errorCount);

    return errorCount > 0;
}

char closerOf(char opener)
{
    switch (opener)
    {
    case '(':
        return ')';
    case '[':
        return ']';
    case '{':
        return '}';
    default:
        return '\0';
    }
}

int checkSyntax(const char *input, int inputLen)
{
    char brackets[STACK_CAPACITY];
    int bracketLines[STACK_CAPACITY];
    int bracketCount = 0;
    int errorCount = 0;
    int line = 1;
    int readHead = 0;

    while (readHead < inputLen)
    {
        char current = input[readHead];
        char next = readHead + 1 < inputLen ? input[readHead + 1] : '\0';

        if (current == '/' && next == '/')
        {
            while (readHead < inputLen && input[readHead] != '\n')
            {
                readHead++;
            }
        }
        else if (current == '/' && next == '*')
        {
            int startLine = line;
            readHead += 2;

            while (readHead + 1 < inputLen && !(input[readHead] == '*' && input[readHead + 1] == '/'))
            {
                if (input[readHead] == '\n')
                {
                    line++;
                }

                readHead++;
            }

            if (readHead + 1 >= inputLen)
            {
                printf("line %d: unterminated comment\n", startLine);
                errorCount++;
                break;
            }

            readHead += 2;
        }
        else if (current == '"' || current == '\'')
        {
            readHead++;

            while (readHead < inputLen && input[readHead] != current && input[readHead] != '\n')
            {
                if (input[readHead] == '\\')
                {
                    readHead++;
                }

                readHead++;
            }

            if (readHead >= inputLen || input[readHead] != current)
            {
                printf("line %d: unterminated %s\n", line, current == '"' ? "string" : "character constant");
                errorCount++;
            }
            else
            {
                readHead++;
            }
        }
        else
        {
            if (current == '\n')
            {
                line++;
            }
            else if (current == '(' || current == '[' || current == '{')
            {
                if (bracketCount >= STACK_CAPACITY)
                {
                    return -1;
                }

                brackets[bracketCount] = current;
                bracketLines[bracketCount] = line;
                bracketCount++;
            }
            else if (current == ')' || current == ']' || current == '}')
            {
                if (bracketCount == 0)
                {
                    printf("line %d: unexpected '%c'\n", line, current);
                    errorCount++;
                }
                else if (closerOf(brackets[bracketCount - 1]) != current)
                {
                    printf("line %d: expected '%c' but found '%c', opened on line %d\n",
                           line, closerOf(brackets[bracketCount - 1]), current, bracketLines[bracketCount - 1]);
                    errorCount++;
                    bracketCount--;
                }
                else
                {
                    bracketCount--;
                }
            }

            readHead++;
        }
    }

    while (bracketCount > 0)
    {
        bracketCount--;
        printf("line %d: '%c' is never closed\n", bracketLines[bracketCount], brackets[bracketCount]);
        errorCount++;
    }

    return errorCount;
}

/*
Exercise 1-23. Write a program to remove all comments from a C program. Don't forget to handle quoted strings and character constants properly. C com- ments do not nest.
*/

#include <stdio.h>

#define BUFFER_LEN (64 * 1024)
#define WriteOrFail(buffer, head, limit, value) \
    do                                          \
    {                                           \
        if ((head) >= (limit))                  \
        {                                       \
            return -1;                          \
        }                                       \
        (buffer)[(head)] = (value);             \
        (head)++;                               \
    } while (0)

int preprocess(const char *input, int inputLen, char *buffer, int bufferLen);

int main(int argc, char **argv)
{
    char inBuffer[BUFFER_LEN];
    char outBuffer[BUFFER_LEN];

    int inLen = (int)fread(inBuffer, sizeof(char), BUFFER_LEN, stdin);
    int outLen = preprocess(inBuffer, inLen, outBuffer, BUFFER_LEN);

    if (outLen < 0)
    {
        printf("an error occurred processing code, input may be too large or have an unterminated comment\n");
        return 1;
    }

    fwrite(outBuffer, sizeof(char), outLen, stdout);

    return 0;
}

int preprocess(const char *input, int inputLen, char *buffer, int bufferLen)
{
    int readHead = 0;
    int writeHead = 0;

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
            readHead += 2;

            while (readHead + 1 < inputLen && !(input[readHead] == '*' && input[readHead + 1] == '/'))
            {
                readHead++;
            }

            if (readHead + 1 >= inputLen)
            {
                return -1;
            }

            readHead += 2;
            WriteOrFail(buffer, writeHead, bufferLen, ' ');
        }
        else if (current == '"' || current == '\'')
        {
            WriteOrFail(buffer, writeHead, bufferLen, current);
            readHead++;

            while (readHead < inputLen && input[readHead] != current && input[readHead] != '\n')
            {
                if (input[readHead] == '\\' && readHead + 1 < inputLen)
                {
                    WriteOrFail(buffer, writeHead, bufferLen, input[readHead]);
                    readHead++;
                }

                WriteOrFail(buffer, writeHead, bufferLen, input[readHead]);
                readHead++;
            }

            if (readHead < inputLen && input[readHead] == current)
            {
                WriteOrFail(buffer, writeHead, bufferLen, current);
                readHead++;
            }
        }
        else
        {
            WriteOrFail(buffer, writeHead, bufferLen, current);
            readHead++;
        }
    }

    return writeHead;
}

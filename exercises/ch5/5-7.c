/*
Exercise 5-7. Rewrite readlines to store lines in an array supplied by main, rather than calling alloc to maintain storage. How much faster is the program?

Answer: barely faster. alloc from the book only moves a pointer forward, so the saving is one function call and one copy of each line, since lines are now read directly into the storage. Reading the input and sorting take almost all of the time.
*/

#include <stdio.h>

#define MAX_LINES 5000
#define MAX_STORAGE 100000

int mygetline(char *line, int maxLine)
{
    char *start = line;
    int c = 0;

    while (line - start < maxLine - 1 && (c = getchar()) != EOF && c != '\n')
    {
        *line++ = (char)c;
    }

    if (c == '\n')
    {
        *line++ = (char)c;
    }

    *line = '\0';
    return (int)(line - start);
}

int readlines(char *lineptr[], int maxLines, char *storage, int storageSize)
{
    char *current = storage;
    char *storageEnd = storage + storageSize;
    int lineCount = 0;
    int length;

    while ((length = mygetline(current, (int)(storageEnd - current))) > 0)
    {
        if (lineCount >= maxLines || current + length >= storageEnd - 1)
        {
            return -1;
        }

        if (*(current + length - 1) == '\n')
        {
            *(current + length - 1) = '\0';
        }

        lineptr[lineCount++] = current;
        current += length + 1;
    }

    return lineCount;
}

void writelines(char *lineptr[], int lineCount)
{
    while (lineCount-- > 0)
    {
        printf("%s\n", *lineptr++);
    }
}

int strCompare(const char *strA, const char *strB)
{
    while (*strA != '\0' && *strA == *strB)
    {
        strA++;
        strB++;
    }

    return (unsigned char)*strA - (unsigned char)*strB;
}

void swap(char *v[], int i, int j)
{
    char *temp = v[i];
    v[i] = v[j];
    v[j] = temp;
}

void quickSort(char *v[], int left, int right)
{
    if (left >= right)
    {
        return;
    }

    swap(v, left, (left + right) / 2);

    int last = left;

    for (int i = left + 1; i <= right; i++)
    {
        if (strCompare(v[i], v[left]) < 0)
        {
            swap(v, ++last, i);
        }
    }

    swap(v, left, last);
    quickSort(v, left, last - 1);
    quickSort(v, last + 1, right);
}

int main(int argc, char **argv)
{
    char *lineptr[MAX_LINES];
    char storage[MAX_STORAGE];
    int lineCount;

    if ((lineCount = readlines(lineptr, MAX_LINES, storage, MAX_STORAGE)) < 0)
    {
        printf("error: input too big to sort\n");
        return 1;
    }

    quickSort(lineptr, 0, lineCount - 1);
    writelines(lineptr, lineCount);

    return 0;
}

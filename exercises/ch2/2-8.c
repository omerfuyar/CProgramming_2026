/*
exercise 2-8. Write a function rightrot(x,n) that returns the value of the integer x rotated to the right by n bitpositions.
*/

#include <stdio.h>

void printBinary(unsigned int number)
{
    for (int i = (sizeof(number) * 8) - 1; i >= 0; i--)
    {
        printf("%u", (number >> (unsigned int)i) & 1U);

        if (i % 8 == 0)
        {
            printf(" ");
        }
    }
}

unsigned int rightrot(unsigned int x, unsigned int n)
{
    unsigned int width = sizeof(unsigned int) * 8;

    n %= width;

    if (n == 0)
    {
        return x;
    }

    return (x >> n) | (x << (width - n));
}

int main(int argc, char **argv)
{
    unsigned int x = 0xdeaddead;
    unsigned int n = 10;

    printf("\nx:\t");
    printBinary(x);
    printf("\nn:\t%d", n);
    printf("\nrghtrt:\t");
    printBinary(rightrot(x, n));
    printf("\n");

    return 0;
}

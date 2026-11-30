/*
exercise 2-6. Write a function setbits(x,p,n,y) that returns x with the n bits that begin at position p set to the right most n bits of y, leaving the other bits unchanged.
*/

#include <stdio.h>

unsigned int setbits(unsigned int x, unsigned int p, unsigned int n, unsigned int y)
{
    if (n == 0 || n > p + 1 || p >= sizeof(unsigned int) * 8)
    {
        return x;
    }

    unsigned int start = p + 1 - n;
    unsigned int mask = ~0U >> ((sizeof(unsigned int) * 8) - n);

    return (x & ~(mask << start)) | ((y & mask) << start);
}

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

int main(int argc, char **argv)
{
    unsigned int x = 0xFFFF0000;
    unsigned int p = 19;
    unsigned int n = 8;
    unsigned int y = 0x000000AB;

    printf("\np:\t%u", p);
    printf("\nn:\t%u", n);
    printf("\nx:\t");
    printBinary(x);
    printf("\ny:\t");
    printBinary(y);
    printf("\nsetbit:\t");
    printBinary(setbits(x, p, n, y));
    printf("\n");

    return 0;
}

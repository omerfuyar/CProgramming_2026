/*
exercise 2-1. Write a program to determine the ranges of char, short, int, and long variables, both singed and unsigned, by printing appropriate values from standard headers and by direct computation. Harder if you compute them: determine the ranges of the various floating-point types.
*/

#include <stdio.h>
#include <limits.h>
#include <float.h>

int isFinite(double value)
{
    return value - value == 0.0;
}

float computeFloatMax(void)
{
    float value = 1.0f;

    while (isFinite(value * 2.0f))
    {
        value *= 2.0f;
    }

    float part = value;

    while (part >= 1.0f)
    {
        part /= 2.0f;

        if (!isFinite(value + part) || value + part == value)
        {
            break;
        }

        value += part;
    }

    return value;
}

double computeDoubleMax(void)
{
    double value = 1.0;

    while (isFinite(value * 2.0))
    {
        value *= 2.0;
    }

    double part = value;

    while (part >= 1.0)
    {
        part /= 2.0;

        if (!isFinite(value + part) || value + part == value)
        {
            break;
        }

        value += part;
    }

    return value;
}

int main(int argc, char **argv)
{
    printf("from headers:\n");
    printf("signed char\t%d to %d\n", SCHAR_MIN, SCHAR_MAX);
    printf("unsigned char\t0 to %u\n", UCHAR_MAX);
    printf("signed short\t%d to %d\n", SHRT_MIN, SHRT_MAX);
    printf("unsigned short\t0 to %u\n", USHRT_MAX);
    printf("signed int\t%d to %d\n", INT_MIN, INT_MAX);
    printf("unsigned int\t0 to %u\n", UINT_MAX);
    printf("signed long\t%ld to %ld\n", LONG_MIN, LONG_MAX);
    printf("unsigned long\t0 to %lu\n", ULONG_MAX);
    printf("float\t\t%g to %g\n", -FLT_MAX, FLT_MAX);
    printf("double\t\t%g to %g\n", -DBL_MAX, DBL_MAX);

    unsigned char ucharMax = (unsigned char)~0;
    unsigned short ushortMax = (unsigned short)~0;
    unsigned int uintMax = ~0U;
    unsigned long ulongMax = ~0UL;

    int scharMax = ucharMax >> 1;
    int shortMax = ushortMax >> 1;
    int intMax = (int)(uintMax >> 1);
    long longMax = (long)(ulongMax >> 1);

    float floatMax = computeFloatMax();
    double doubleMax = computeDoubleMax();

    printf("\ncomputed:\n");
    printf("signed char\t%d to %d\n", -scharMax - 1, scharMax);
    printf("unsigned char\t0 to %u\n", ucharMax);
    printf("signed short\t%d to %d\n", -shortMax - 1, shortMax);
    printf("unsigned short\t0 to %u\n", ushortMax);
    printf("signed int\t%d to %d\n", -intMax - 1, intMax);
    printf("unsigned int\t0 to %u\n", uintMax);
    printf("signed long\t%ld to %ld\n", -longMax - 1, longMax);
    printf("unsigned long\t0 to %lu\n", ulongMax);
    printf("float\t\t%g to %g\n", -floatMax, floatMax);
    printf("double\t\t%g to %g\n", -doubleMax, doubleMax);

    return 0;
}

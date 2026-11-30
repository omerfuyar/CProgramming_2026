/*
Exercise 4-3. Given the basic framework, it's straightforward to extend the cal- culator. Add the modulus (%) operator and provisions for negative numbers.
*/

#include <stdio.h>
#include <stdlib.h>

#define STACK_CAPACITY 256
#define INPUT_STR "-1 2 - 4 5 + * 7 %"

typedef struct
{
    int count;
    int data[STACK_CAPACITY];
} Stack;

void stackPush(Stack *stack, int value)
{
    if (stack->count >= STACK_CAPACITY)
    {
        printf("stack is full, can't push '%d'\n", value);
        exit(1);
    }

    stack->data[stack->count] = value;
    stack->count++;
}

int stackPop(Stack *stack)
{
    if (stack->count <= 0)
    {
        printf("stack is empty\n");
        exit(1);
    }

    stack->count--;
    return stack->data[stack->count];
}

int strNextToken(const char *str, int *retLength)
{
    int i = 0;

    if (str[i] == ' ')
    {
        while (str[i] == ' ' && str[i] != '\0')
        {
            i++;
        }

        *retLength = 0;
    }
    else
    {
        while (str[i] != ' ' && str[i] != '\0')
        {
            i++;
        }

        *retLength = i;

        while (str[i] == ' ' && str[i] != '\0')
        {
            i++;
        }
    }

    return i;
}

int strIsNumber(const char *str, int strLen)
{
    int i = 0;

    if (str[0] == '-' && strLen > 1)
    {
        i++;
    }

    if (i >= strLen)
    {
        return 0;
    }

    while (i < strLen)
    {
        if (str[i] < '0' || str[i] > '9')
        {
            return 0;
        }

        i++;
    }

    return 1;
}

int strToInt(const char *str, int strLen)
{
    int result = 0;
    int sign = 1;
    int start = 0;

    if (str[0] == '-')
    {
        sign = -1;
        start = 1;
    }

    int i = strLen - 1;

    while (i >= start)
    {
        if (str[i] < '0' || str[i] > '9')
        {
            printf("str '%.*s' not a number\n", strLen, str);
            exit(1);
        }

        int digitValue = str[i] - '0';

        for (int j = 0; j < (strLen - i - 1); j++)
        {
            digitValue *= 10;
        }

        result += digitValue;

        i--;
    }

    return sign * result;
}

int strToOpt(const char *str, int strLen)
{
    if (strLen != 1)
    {
        printf("invalid operator '%.*s'\n", strLen, str);
        exit(1);
    }

    switch (*str)
    {
    case '-':
    case '+':
    case '*':
    case '/':
    case '%':
        return *str;
    default:
        printf("invalid operator '%.*s'\n", strLen, str);
        exit(1);
        break;
    }
}

int calculate(const char *str)
{
    Stack stack = {0};

    int currentTokenLen = 0;
    const char *currentToken = str;

    while (*currentToken != '\0')
    {
        int advance = strNextToken(currentToken, &currentTokenLen);

        if (currentTokenLen > 0)
        {
            if (strIsNumber(currentToken, currentTokenLen))
            {
                stackPush(&stack, strToInt(currentToken, currentTokenLen));
            }
            else
            {
                int operator = strToOpt(currentToken, currentTokenLen);
                int right = stackPop(&stack);
                int left = stackPop(&stack);

                switch (operator)
                {
                case '+':
                    stackPush(&stack, left + right);
                    break;
                case '-':
                    stackPush(&stack, left - right);
                    break;
                case '*':
                    stackPush(&stack, left * right);
                    break;
                case '/':
                case '%':
                    if (right == 0)
                    {
                        printf("division by zero\n");
                        exit(1);
                    }

                    stackPush(&stack, operator == '/' ? left / right : left % right);
                    break;
                default:
                    break;
                }
            }
        }

        currentToken += advance;
    }

    return stackPop(&stack);
}

int main()
{
    printf("result of '%s' is '%d'\n", INPUT_STR, calculate(INPUT_STR));
    return 0;
}

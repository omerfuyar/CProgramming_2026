/*
Exercise 5-10. Write the program expr, which evaluates a reverse Polish expression from the command line, where each operator or operand is a separate argument. For example,
    expr 2 3 4 + *
evaluates 2 x (3+4).
*/

#include <stdio.h>
#include <stdlib.h>

#define STACK_CAPACITY 256

typedef struct
{
    int count;
    double data[STACK_CAPACITY];
} Stack;

void stackPush(Stack *stack, double value)
{
    if (stack->count >= STACK_CAPACITY)
    {
        printf("stack is full, can't push '%g'\n", value);
        exit(1);
    }

    stack->data[stack->count] = value;
    stack->count++;
}

double stackPop(Stack *stack)
{
    if (stack->count <= 0)
    {
        printf("stack is empty\n");
        exit(1);
    }

    stack->count--;
    return stack->data[stack->count];
}

int isDigit(char c)
{
    return c >= '0' && c <= '9';
}

int isNumber(const char *str)
{
    if (*str == '-' || *str == '+')
    {
        str++;
    }

    if (*str == '.')
    {
        str++;
    }

    return isDigit(*str);
}

int main(int argc, char **argv)
{
    Stack stack = {0};

    if (argc < 2)
    {
        printf("usage: %s <reverse polish expression>, eg. %s 2 3 4 + '*'\n", argv[0], argv[0]);
        return 1;
    }

    while (--argc > 0)
    {
        const char *arg = *++argv;
        double right = 0.0;

        if (isNumber(arg))
        {
            stackPush(&stack, atof(arg));
            continue;
        }

        if (arg[1] != '\0')
        {
            printf("invalid operator '%s'\n", arg);
            return 1;
        }

        switch (*arg)
        {
        case '+':
            stackPush(&stack, stackPop(&stack) + stackPop(&stack));
            break;
        case '-':
            right = stackPop(&stack);
            stackPush(&stack, stackPop(&stack) - right);
            break;
        case '*':
        case 'x':
            stackPush(&stack, stackPop(&stack) * stackPop(&stack));
            break;
        case '/':
            right = stackPop(&stack);

            if (right == 0.0)
            {
                printf("division by zero\n");
                return 1;
            }

            stackPush(&stack, stackPop(&stack) / right);
            break;
        default:
            printf("invalid operator '%s'\n", arg);
            return 1;
        }
    }

    double result = stackPop(&stack);

    if (stack.count != 0)
    {
        printf("too many operands\n");
        return 1;
    }

    printf("%g\n", result);

    return 0;
}

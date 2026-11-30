/*
Exercise 4-5. Add access to library functions like sin, exp, and pow. See <math.h> in Appendix B, Section 4.
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define STACK_CAPACITY 256
#define INPUT_STR "2 3 pow 0.5 sin ? + 1 exp * 10 %"

typedef enum
{
    Operator_Add,
    Operator_Subtract,
    Operator_Multiply,
    Operator_Divide,
    Operator_Modulus,
    Operator_Print,
    Operator_Duplicate,
    Operator_Swap,
    Operator_Clear,
    Operator_Sin,
    Operator_Cos,
    Operator_Exp,
    Operator_Sqrt,
    Operator_Pow,
} Operator;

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

double stackPeek(const Stack *stack)
{
    if (stack->count <= 0)
    {
        printf("stack is empty\n");
        exit(1);
    }

    return stack->data[stack->count - 1];
}

void stackDuplicate(Stack *stack)
{
    stackPush(stack, stackPeek(stack));
}

void stackSwap(Stack *stack)
{
    double top = stackPop(stack);
    double second = stackPop(stack);

    stackPush(stack, top);
    stackPush(stack, second);
}

void stackClear(Stack *stack)
{
    stack->count = 0;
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

int strEquals(const char *str, int strLen, const char *name)
{
    int i = 0;

    while (i < strLen && name[i] != '\0')
    {
        if (str[i] != name[i])
        {
            return 0;
        }

        i++;
    }

    return i == strLen && name[i] == '\0';
}

int strIsNumber(const char *str, int strLen)
{
    int i = 0;
    int digitCount = 0;
    int dotCount = 0;

    if (str[0] == '-' && strLen > 1)
    {
        i++;
    }

    while (i < strLen)
    {
        if (str[i] == '.')
        {
            dotCount++;
        }
        else if (str[i] >= '0' && str[i] <= '9')
        {
            digitCount++;
        }
        else
        {
            return 0;
        }

        i++;
    }

    return digitCount > 0 && dotCount <= 1;
}

double strToDouble(const char *str, int strLen)
{
    double result = 0.0;
    double sign = 1.0;
    double fraction = 1.0;
    int afterDot = 0;
    int i = 0;

    if (str[0] == '-')
    {
        sign = -1.0;
        i++;
    }

    while (i < strLen)
    {
        if (str[i] == '.')
        {
            afterDot = 1;
        }
        else
        {
            result = result * 10.0 + (str[i] - '0');

            if (afterDot)
            {
                fraction *= 10.0;
            }
        }

        i++;
    }

    return sign * result / fraction;
}

Operator strToOpt(const char *str, int strLen)
{
    const struct
    {
        const char *name;
        Operator operator;
    } operators[] = {
        {"+", Operator_Add},
        {"-", Operator_Subtract},
        {"*", Operator_Multiply},
        {"/", Operator_Divide},
        {"%", Operator_Modulus},
        {"?", Operator_Print},
        {"d", Operator_Duplicate},
        {"s", Operator_Swap},
        {"c", Operator_Clear},
        {"sin", Operator_Sin},
        {"cos", Operator_Cos},
        {"exp", Operator_Exp},
        {"sqrt", Operator_Sqrt},
        {"pow", Operator_Pow},
    };

    for (int i = 0; i < (int)(sizeof(operators) / sizeof(operators[0])); i++)
    {
        if (strEquals(str, strLen, operators[i].name))
        {
            return operators[i].operator;
        }
    }

    printf("invalid operator '%.*s'\n", strLen, str);
    exit(1);
}

void applyOperator(Stack *stack, Operator operator)
{
    double right = 0.0;

    switch (operator)
    {
    case Operator_Add:
        stackPush(stack, stackPop(stack) + stackPop(stack));
        break;
    case Operator_Subtract:
        right = stackPop(stack);
        stackPush(stack, stackPop(stack) - right);
        break;
    case Operator_Multiply:
        stackPush(stack, stackPop(stack) * stackPop(stack));
        break;
    case Operator_Divide:
    case Operator_Modulus:
        right = stackPop(stack);

        if (right == 0.0)
        {
            printf("division by zero\n");
            exit(1);
        }

        stackPush(stack, operator == Operator_Divide ? stackPop(stack) / right : fmod(stackPop(stack), right));
        break;
    case Operator_Print:
        printf("top of the stack is '%g'\n", stackPeek(stack));
        break;
    case Operator_Duplicate:
        stackDuplicate(stack);
        break;
    case Operator_Swap:
        stackSwap(stack);
        break;
    case Operator_Clear:
        stackClear(stack);
        break;
    case Operator_Sin:
        stackPush(stack, sin(stackPop(stack)));
        break;
    case Operator_Cos:
        stackPush(stack, cos(stackPop(stack)));
        break;
    case Operator_Exp:
        stackPush(stack, exp(stackPop(stack)));
        break;
    case Operator_Sqrt:
        stackPush(stack, sqrt(stackPop(stack)));
        break;
    case Operator_Pow:
        right = stackPop(stack);
        stackPush(stack, pow(stackPop(stack), right));
        break;
    }
}

double calculate(const char *str)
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
                stackPush(&stack, strToDouble(currentToken, currentTokenLen));
            }
            else
            {
                applyOperator(&stack, strToOpt(currentToken, currentTokenLen));
            }
        }

        currentToken += advance;
    }

    return stackPop(&stack);
}

int main()
{
    printf("result of '%s' is '%g'\n", INPUT_STR, calculate(INPUT_STR));
    return 0;
}

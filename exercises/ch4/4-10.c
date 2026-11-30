/*
Exercise 4-10. An alternate organization uses getline to read an entire input line; this makes getch and ungetch unnecessary. Revise the calculator to use this approach.
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define STACK_CAPACITY 256
#define VARIABLE_COUNT 26
#define LAST_PRINTED_NAME '_'
#define MAX_LINE 1000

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

double variables[VARIABLE_COUNT];
double lastPrinted;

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

int isSeparator(char c)
{
    return c == ' ' || c == '\t' || c == '\n';
}

int strIsBlank(const char *str)
{
    for (int i = 0; str[i] != '\0'; i++)
    {
        if (!isSeparator(str[i]))
        {
            return 0;
        }
    }

    return 1;
}

int mygetline(char *line, int maxLine)
{
    int c = 0;
    int i = 0;

    while (i < maxLine - 1 && (c = getchar()) != EOF && c != '\n')
    {
        line[i] = (char)c;
        i++;
    }

    if (c == '\n')
    {
        line[i] = (char)c;
        i++;
    }

    line[i] = '\0';
    return i;
}

int strNextToken(const char *str, int *retLength)
{
    int i = 0;

    if (isSeparator(str[i]))
    {
        while (isSeparator(str[i]) && str[i] != '\0')
        {
            i++;
        }

        *retLength = 0;
    }
    else
    {
        while (!isSeparator(str[i]) && str[i] != '\0')
        {
            i++;
        }

        *retLength = i;

        while (isSeparator(str[i]) && str[i] != '\0')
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
        lastPrinted = stackPeek(stack);
        printf("top of the stack is '%g'\n", lastPrinted);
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

int isVariableName(char c)
{
    return c >= 'A' && c <= 'Z';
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
            else if (currentTokenLen == 1 && isVariableName(currentToken[0]))
            {
                stackPush(&stack, variables[currentToken[0] - 'A']);
            }
            else if (currentTokenLen == 1 && currentToken[0] == LAST_PRINTED_NAME)
            {
                stackPush(&stack, lastPrinted);
            }
            else if (currentTokenLen == 2 && currentToken[0] == '=' && isVariableName(currentToken[1]))
            {
                variables[currentToken[1] - 'A'] = stackPop(&stack);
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
    char line[MAX_LINE];

    while (mygetline(line, MAX_LINE) > 0)
    {
        if (strIsBlank(line))
        {
            continue;
        }

        lastPrinted = calculate(line);
        printf("result is '%g'\n", lastPrinted);
    }

    return 0;
}

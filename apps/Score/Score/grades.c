/*
Assignment. Write a program that grades students' scores read from a file, and looks for a student's grade.
    Input : each student's registration NO, name, KOR, ENG, MATH (0~100), elements separated by '\t'.
    Output : file with all elements of the input plus total, average and grade.
        Reg.NO name KOR ENG MATH total avg grade
    Records (1000 or more) are generated with the random number functions of the standard C library.
    A grade can be looked up by registration NO or name.
    The sorting method is selected by conditional compile and its processing time is reported.
    File names are passed as command line arguments.

Usage:
    grades -g <input file> [record count]           generate random score cards
    grades <input file> <output file> [reg no|name] grade, sort, write and look up

Compile with -DSORT_METHOD=SORT_BUBBLE to use bubble sort instead of qsort.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SORT_QUICK 1
#define SORT_BUBBLE 2

#ifndef SORT_METHOD
#define SORT_METHOD SORT_QUICK
#endif

#define NAME_LENGTH 32
#define LINE_LENGTH 256
#define SUBJECT_COUNT 3
#define DEFAULT_RECORD_COUNT 1000
#define FIRST_REG_NO 20260001

typedef struct
{
    int regNo;
    char name[NAME_LENGTH];
    int scores[SUBJECT_COUNT];
    int total;
    double average;
    char grade;
} Student;

const char *surnames[] = {"Kim", "Lee", "Park", "Choi", "Jung", "Kang", "Cho", "Yoon", "Jang", "Lim", "Han", "Oh"};
const char *syllables[] = {"min", "jun", "seo", "yeon", "ji", "hoon", "woo", "hyun", "su", "bin", "ha", "eun", "do", "yun", "jae", "won"};

#define SURNAME_COUNT (int)(sizeof(surnames) / sizeof(surnames[0]))
#define SYLLABLE_COUNT (int)(sizeof(syllables) / sizeof(syllables[0]))

void generateName(char *name, int size)
{
    const char *first = syllables[rand() % SYLLABLE_COUNT];
    const char *second = syllables[rand() % SYLLABLE_COUNT];

    snprintf(name, (size_t)size, "%s %c%s%s", surnames[rand() % SURNAME_COUNT], *first - 'a' + 'A', first + 1, second);
}

int generateFile(const char *fileName, int count)
{
    FILE *file = fopen(fileName, "w");
    if (file == NULL)
    {
        return 0;
    }

    char name[NAME_LENGTH];

    for (int i = 0; i < count; i++)
    {
        generateName(name, NAME_LENGTH);
        fprintf(file, "%d\t%s\t%d\t%d\t%d\n", FIRST_REG_NO + i, name, rand() % 101, rand() % 101, rand() % 101);
    }

    fclose(file);
    return 1;
}

char calculateGrade(double average)
{
    if (average >= 90.0)
    {
        return 'A';
    }

    if (average >= 80.0)
    {
        return 'B';
    }

    if (average >= 70.0)
    {
        return 'C';
    }

    if (average >= 60.0)
    {
        return 'D';
    }

    return 'F';
}

void gradeStudent(Student *student)
{
    int *score = student->scores;

    student->total = 0;

    while (score < student->scores + SUBJECT_COUNT)
    {
        student->total += *score++;
    }

    student->average = (double)student->total / SUBJECT_COUNT;
    student->grade = calculateGrade(student->average);
}

int isValidScore(int score)
{
    return score >= 0 && score <= 100;
}

Student *readStudents(const char *fileName, int *count)
{
    FILE *file = fopen(fileName, "r");
    if (file == NULL)
    {
        return NULL;
    }

    int capacity = DEFAULT_RECORD_COUNT;
    Student *students = malloc((size_t)capacity * sizeof(Student));
    if (students == NULL)
    {
        fclose(file);
        return NULL;
    }

    char line[LINE_LENGTH];
    *count = 0;

    while (fgets(line, LINE_LENGTH, file) != NULL)
    {
        if (*count >= capacity)
        {
            capacity *= 2;
            Student *grown = realloc(students, (size_t)capacity * sizeof(Student));
            if (grown == NULL)
            {
                free(students);
                fclose(file);
                return NULL;
            }

            students = grown;
        }

        Student *student = students + *count;

        if (sscanf(line, "%d\t%31[^\t]\t%d\t%d\t%d",
                   &student->regNo, student->name,
                   &student->scores[0], &student->scores[1], &student->scores[2]) != 5)
        {
            continue;
        }

        if (!isValidScore(student->scores[0]) || !isValidScore(student->scores[1]) || !isValidScore(student->scores[2]))
        {
            fprintf(stderr, "skipping %d: score out of range\n", student->regNo);
            continue;
        }

        gradeStudent(student);
        (*count)++;
    }

    fclose(file);
    return students;
}

int compareStudents(const void *a, const void *b)
{
    const Student *studentA = a;
    const Student *studentB = b;

    if (studentA->total != studentB->total)
    {
        return studentB->total - studentA->total;
    }

    return (studentA->regNo > studentB->regNo) - (studentA->regNo < studentB->regNo);
}

void swapStudents(Student *a, Student *b)
{
    Student temp = *a;
    *a = *b;
    *b = temp;
}

void bubbleSort(Student *students, int count)
{
    for (Student *last = students + count - 1; last > students; last--)
    {
        int swapped = 0;

        for (Student *current = students; current < last; current++)
        {
            if (compareStudents(current, current + 1) > 0)
            {
                swapStudents(current, current + 1);
                swapped = 1;
            }
        }

        if (!swapped)
        {
            break;
        }
    }
}

double sortStudents(Student *students, int count)
{
    clock_t start = clock();

#if SORT_METHOD == SORT_BUBBLE
    bubbleSort(students, count);
#else
    qsort(students, (size_t)count, sizeof(Student), compareStudents);
#endif

    return (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

void printStudent(FILE *file, const Student *student)
{
    fprintf(file, "%d\t%s\t%d\t%d\t%d\t%d\t%.2f\t%c\n",
            student->regNo, student->name,
            student->scores[0], student->scores[1], student->scores[2],
            student->total, student->average, student->grade);
}

int writeStudents(const char *fileName, const Student *students, int count)
{
    FILE *file = fopen(fileName, "w");
    if (file == NULL)
    {
        return 0;
    }

    fprintf(file, "Reg.NO\tName\tKOR\tENG\tMATH\tTotal\tAvg\tGrade\n");

    for (const Student *student = students; student < students + count; student++)
    {
        printStudent(file, student);
    }

    fclose(file);
    return 1;
}

int isNumeric(const char *str)
{
    if (*str == '\0')
    {
        return 0;
    }

    while (*str >= '0' && *str <= '9')
    {
        str++;
    }

    return *str == '\0';
}

int findStudents(const Student *students, int count, const char *key)
{
    int byRegNo = isNumeric(key);
    int regNo = atoi(key);
    int found = 0;

    for (const Student *student = students; student < students + count; student++)
    {
        if (byRegNo ? student->regNo == regNo : strcmp(student->name, key) == 0)
        {
            printf("rank %d/%d: ", (int)(student - students) + 1, count);
            printStudent(stdout, student);
            found++;
        }
    }

    return found;
}

int main(int argc, char **argv)
{
    srand((unsigned)time(NULL));

    if (argc >= 3 && strcmp(argv[1], "-g") == 0)
    {
        int count = argc >= 4 ? atoi(argv[3]) : DEFAULT_RECORD_COUNT;

        if (count <= 0)
        {
            fprintf(stderr, "%s: invalid record count '%s'\n", argv[0], argv[3]);
            return 1;
        }

        if (!generateFile(argv[2], count))
        {
            fprintf(stderr, "%s: can't open %s\n", argv[0], argv[2]);
            return 1;
        }

        printf("generated %d records in %s\n", count, argv[2]);
        return 0;
    }

    if (argc < 3)
    {
        printf("usage: %s -g <input file> [record count]\n", argv[0]);
        printf("       %s <input file> <output file> [reg no|name]\n", argv[0]);
        return 1;
    }

    int count = 0;
    Student *students = readStudents(argv[1], &count);
    if (students == NULL)
    {
        fprintf(stderr, "%s: can't read %s\n", argv[0], argv[1]);
        return 1;
    }

    double elapsed = sortStudents(students, count);

#if SORT_METHOD == SORT_BUBBLE
    printf("bubble sort: %d records in %.3f ms\n", count, elapsed);
#else
    printf("quicksort: %d records in %.3f ms\n", count, elapsed);
#endif

    if (!writeStudents(argv[2], students, count))
    {
        fprintf(stderr, "%s: can't open %s\n", argv[0], argv[2]);
        free(students);
        return 1;
    }

    printf("wrote %d records to %s\n", count, argv[2]);

    if (argc >= 4 && findStudents(students, count, argv[3]) == 0)
    {
        printf("no student found for '%s'\n", argv[3]);
    }

    free(students);
    return 0;
}

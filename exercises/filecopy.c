/*
Reads each number from an input file and writes it rounded to 2 decimal places on a line of an output file.
*/

#include <stdio.h>

int main(int argc, char**argv)
{
	FILE* inputFile = fopen("indata.txt", "r");
	if (inputFile == NULL)
	{
		fprintf(stderr, "%s: can't open indata.txt\n", argv[0]);
		return 1;
	}

	FILE* outputFile = fopen("outdata.txt", "w");
	if (outputFile == NULL)
	{
		fprintf(stderr, "%s: can't open outdata.txt\n", argv[0]);
		fclose(inputFile);
		return 1;
	}

	double number;
	while (fscanf(inputFile, "%lf", &number) == 1)
	{
		fprintf(outputFile, "%.2f\n", number);
	}

	fclose(inputFile);
	fclose(outputFile);

	return 0;
}

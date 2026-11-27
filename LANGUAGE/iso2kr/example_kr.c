/*-------------------------------------------------------------------------------------------------
 * File:        example_kr.c
 *
 * Description: Test input for iso2kr: a small program with ISO C function definitions,
 *              opening braces on their own lines.
 * Owner:       afoe / cla
 * Version:     0.11
 *
 * This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
 *
 * Edition History
 *---------+-----+--------------------------------------------------------------------------+------
 * Date    | Ver.| Description                                                              | By
 *---------+-----+--------------------------------------------------------------------------+------
 * 26-09-08| 0.10| Initial version                                                          | cla
 * 26-11-25| 0.11| File and function headers, comments in English                           | cla
 *---------+-----+--------------------------------------------------------------------------+----*/

#include <stdio.h>

// ISO C style - modern function declarations
int add(int a, int b)
{
    return a + b;
}

int multiply(int x, int y)
{
    int result = x * y;
    return result;
}

void printHello(const char *name)
{
    printf("Hello, %s!\n", name);
}

int main(int argc, char *argv[])
{
    int sum = add(5, 3);
    int product = multiply(4, 7);

    printf("Sum: %d\n", sum);
    printf("Product: %d\n", product);
    printHello("World");

    return 0;
}

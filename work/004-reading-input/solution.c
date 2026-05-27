/*
 * cday problem: 004-reading-input - Reading input
 *
 * Goal:
 * Write a program that reads two integers from standard input and prints each value plus their sum using the labels in the test.
 *
 * Completion conditions:
 * For input `8 13`, print `first: 8`, `second: 13`, and `sum: 21` on separate lines. Also handle negative values such as `-5 3`.
 *
 * Complete with: cday check
 */

#include <stdio.h>

int main(void)
{
  int x, y;
  scanf("%d %d", &x, &y);
  int sum = x + y;
  printf("first: %d\nsecond: %d\nsum: %d\n", x, y, sum);
    return 0;
}

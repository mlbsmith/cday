/*
 * cday problem: 007-loop-table - Loop table
 *
 * Goal:
 * Write a program that reads a positive limit and prints a table of values from 1 through that limit.
 *
 * Completion conditions:
 * For input `4`, print a header `n square cube`, then rows for 1 through 4 with each number, its square, and its cube separated by single spaces.
 *
 * Complete with: cday check
 */

#include <stdio.h>

int main(void)
{
  int x;
  scanf("%d", &x);
  printf("n square cube\n");
  for (int i = 1; i <= x; i++)
  {
    printf("%d %d %d\n", i, i * i, i * i * i);
  }
    return 0;
}

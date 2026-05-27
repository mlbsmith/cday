/*
 * cday problem: 003-variables-and-arithmetic - Variables and arithmetic
 *
 * Goal:
 * Write a program that stores a day count in an int, computes the equivalent number of minutes, and prints the required result.
 *
 * Completion conditions:
 * Standard output must be exactly `7 days = 10080 minutes` followed by a newline.
 *
 * Check with: cday check
 */

#include <stdio.h>

int main(void)
{
  int minutes = 7 * 24 * 60;
  printf("7 days = %d minutes\n", minutes);
    return 0;
}

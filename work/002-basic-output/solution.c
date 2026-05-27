/*
 * cday problem: 002-basic-output - Basic output
 *
 * Goal:
 * Write a program that uses more than one printf call to produce a precise three-line output.
 *
 * Completion conditions:
 * Standard output must be exactly three lines: line 1 `C day`, line 2 `"practice"`, line 3 is `backslash:` followed by one space and one backslash character. Each line must end with a newline.
 *
 * Check with: cday check
 */

#include <stdio.h>

int main(void)
{
  printf("C day\n");
  printf("\"practice\"\n");
  printf("backslash: \\\n");
    return 0;
}

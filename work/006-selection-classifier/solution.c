/*
 * cday problem: 006-selection-classifier - Selection classifier
 *
 * Goal:
 * Write a program that reads one integer and classifies it as negative, zero, small positive (1 through 9), or large positive (10 or more).
 *
 * Completion conditions:
 * Print exactly one classification line: `negative`, `zero`, `small positive`, or `large positive` for the tested inputs.
 *
 * Complete with: cday check
 */

#include <stdio.h>

int main(void)
{
  int x;
  scanf("%d", &x);
  if (x < 0)
  {
    printf("negative\n");
  }
  else if (x == 0)
  {
    printf("zero\n");
  }
  else if (x > 0 && x < 10)
  {
    printf("small positive\n");
  }
  else
  {
    printf("large positive\n");
  }
    return 0;
}

/*
 * cday problem: 005-formatted-output - Formatted output
 *
 * Goal:
 * Write a program that prints a tiny receipt with aligned columns and fixed two-decimal prices.
 *
 * Completion conditions:
 * Standard output must be exactly four aligned lines: `item        price`, `notebook     2.50`, `pencil       0.75`, and `total        3.25`.
 *
 * Complete with: cday check
 */

#include <stdio.h>

int main(void)
{
    printf("item        price\n");
    printf("notebook     2.50\n");
    printf("pencil       0.75\n");
    printf("total        3.25\n");
    return 0;
}

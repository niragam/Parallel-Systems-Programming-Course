#include <stdio.h>
#include <string.h>
#include "libstr.h"

#define arraySize(x) (sizeof(x) / sizeof(x[0]))

int main(void) {
    int (*functions[])(char *, char *) = {hamming_dist, b64_distance};
    int numFuncs = arraySize(functions);
    char *descriptions[] = {"hamming distance", "base64 distance"};
    int choice = 0;

    char str1[MAX_STR] = {0}, str2[MAX_STR] = {0};

    while (choice != numFuncs + 1) {
        puts("Choose an option:");
        for (int i = 0; i < numFuncs; i++) {
            printf("\t%d. %s\n", i + 1, descriptions[i]);
        }
        printf("\t%d. exit\n", numFuncs + 1);

        if (scanf("%d", &choice) != 1) {
            break;
        }

        if (1 <= choice && choice <= numFuncs) {
            puts("Enter two strings:");
            memset(str1, 0, MAX_STR);
            memset(str2, 0, MAX_STR);
            if (scanf("%255s %255s", str1, str2) != 2) {
                break;
            }
            int res = functions[choice - 1](str1, str2);
            printf("Result: %d\n", res);
        }
    }

    return 0;
}

#include <stdio.h>

int main(void) {
    int a = 5;
    const char *c = "Proverka";
    printf("%s\n", "");
    printf("%s\n", "Variable Declaration:");
    printf("%s %d\n", "int: ", a);
    printf("%s %s\n", "string: ", c);
    printf("%s\n", "");
    printf("%s\n", "Arithmetic Operations:");
    int plus = (a + 2);
    int umnojenie = (a * 2);
    int minus = (10 - 7);
    int delenie = (10 / 2);
    printf("%s %d\n", "Addition: ", plus);
    printf("%s %d\n", "Multiplication: ", umnojenie);
    printf("%s %d\n", "Subtraction: ", minus);
    printf("%s %d\n", "Division: ", delenie);
    printf("%s\n", "");
    printf("%s\n", "Comparison and if/else:");
    if ((a < 50)) {
    printf("%s\n", "if: Its good");
    }
    if ((a < 1)) {
    printf("%s\n", "if: Its bad");
    } else {
    printf("%s\n", "else: Its good");
    }
    printf("%s\n", "");
    printf("%s\n", "For loop:");
    int n = 4;
    while ((n > 0)) {
    printf("%s\n", "All good");
    n--;
    }
    printf("%s\n", "");
    return 0;
}

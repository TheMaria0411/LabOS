#include <stdio.h>

float sin_integral(float a, float b, float h);
float e(int x);

int main(void) {
    int func;
    printf("Enter 1 a b h  or  2 x\n");
    while (scanf("%d", &func) == 1) {
        if (func == 1) {
            float a, b, h;
            if (scanf("%f %f %f", &a, &b, &h) != 3) {
                printf("Wrong args\n");
                continue;
            }
            printf("sin_integral = %f\n", sin_integral(a, b, h));
        }else if (func == 2) {
            int x;
            if (scanf("%d", &x) != 1) {
                printf("Wrong args\n");
                continue;
            }
            printf("e = %f\n", e(x));
        } else {
            printf("Wrong function\n");
        }
    }
    return 0;
}

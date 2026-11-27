#include <math.h>

float sin_integral(float a, float b, float h) {
    if (h <= 0) return 0.0f;
    int n = (int)((b - a) / h);
    if (n <= 0) return 0.0f;
    
    h = (b - a) / n;
    float sum = 0.0f;
    
    for (int i = 1; i < n; i++) {
        float x_l = a + i * h;
        float x_r = a + (i + 1) * h;
        sum += (sinf(x_l) + sinf(x_r)) / 2.0f * h;
    }
    return sum;
}

float e(int x) {
    if (x < 0) return 0.0f;
    
    float sum = 1.0f;
    float factorial = 1.0f;
    
    for (int i = 1; i <= x; i++) {
        factorial *= i;
        sum += 1.0f / factorial;
    }
    return sum;
}

#include <math.h>

float sin_integral(float a, float b, float h) {
    if (h <= 0) return 0.0f;
    int n = (int)((b - a) / h);
    if (n <= 0) return 0.0f;
    
    h = (b - a) / n;
    float sum = 0.0f;
    
    for (int i = 0; i < n; i++) {
        float x = a + i * h;
        sum += sinf(x) * h;
    }
    return sum;
}

float e(int x) {
    if (x <= 0) return 1.0f;
    return powf(1.0f + 1.0f / x, x);
}

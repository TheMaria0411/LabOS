#ifndef LIBRARY_H
#define LIBRARY_H

float sin_integral(float a, float b, float h);
typedef float sin_integral_func(float a, float b, float h);

float e(int x);
typedef float e_func(int x);

#endif

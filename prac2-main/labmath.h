#ifndef LABMATH_H
#define LABMATH_H

#include <stdint.h>

#ifdef _WIN32
#ifdef LABMATH_BUILD
#define LAB_API __declspec(dllexport)
#else
#define LAB_API __declspec(dllimport)
#endif
#else
#define LAB_API
#endif

LAB_API uint32_t rnd(void);
LAB_API double sum(const double *values, int count);
LAB_API float rsqrt(float x);
LAB_API float lab_rsqrt(float x);
LAB_API void smooth(double *values, int count, double alpha);

#endif

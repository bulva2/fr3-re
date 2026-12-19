/* \modules5\maths\miscmath.c. Header name is ours, names are FR2's. */
#ifndef MATHS_H
#define MATHS_H

extern int ibound(int value, int min, int max);
extern unsigned int uibound(unsigned int value, unsigned int min, unsigned int max);
extern float fast_modf(float value, float *iptr);
extern float frac(float value);
extern int log_base_2(int val);
extern int roundup_pow2(int val);
extern void quantize_value(float *val, float tolerance);

#endif

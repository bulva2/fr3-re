/* Floating-point control word (src/unnamed/fpu.c). Header name is ours. */
#ifndef FPU_H
#define FPU_H

extern void set_fpu_control_word(void);
/* Parameters on the stack, popped by the function; registers as in the default convention. */
extern void float_to_int(float value, int *result);
#pragma aux float_to_int parm [];
extern void double_to_int(double value, int *result);
#pragma aux double_to_int parm [];

#endif

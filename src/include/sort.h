/* Object 91 (src/unnamed/obj091.c): quicksort and binary search over arrays. Header name is ours. */
#ifndef SORT_H
#define SORT_H

extern void func_42f160(void *array, int number_of_elements, int element_size, int (*compare)(void *a, void *b));
extern int func_42f2d0(void *key, void *array, int first, int last, int element_size, int (*compare)(void *a, void *b));

#endif

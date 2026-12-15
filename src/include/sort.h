/* src/unnamed/sort.c: quicksort and binary search over arrays. Header name is ours. */
#ifndef SORT_H
#define SORT_H

extern void quicksort_array(void *array, int number_of_elements, int element_size, int (*compare)(void *a, void *b));
extern int binary_search_array(void *key, void *array, int first, int last, int element_size, int (*compare)(void *a, void *b));

#endif

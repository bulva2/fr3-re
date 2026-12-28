/* pcstubs.c: aligned allocation, and functions that only do something on other platforms. Header name is ours. */
#ifndef PCSTUBS_H
#define PCSTUBS_H

extern void *aligned_malloc(int size, unsigned int align);
extern void aligned_free(void *p);
extern int aligned_size(void *p);

#endif

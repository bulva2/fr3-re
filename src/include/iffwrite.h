/* iff.c: writing big-endian values to a file. Header name is ours. */
#ifndef IFFWRITE_H
#define IFFWRITE_H

#include <stdio.h>

extern void write_big_endian_int(int value, FILE *fp);
extern void write_big_endian_word(unsigned short value, FILE *fp);

#endif

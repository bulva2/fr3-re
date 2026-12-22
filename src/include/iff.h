/* Big-endian values read from a file in memory (src/unnamed/iff.c). Header name is ours. */
#ifndef IFF_H
#define IFF_H

extern int read_memory_big_endian_int(unsigned char **data);
/* Defined as int in iff.c, but its callers sign-extend the result again: they saw a short. */
extern short read_memory_big_endian_short(unsigned char **data);
extern int read_memory_big_endian_word(unsigned char **data);
extern float read_memory_big_endian_float(unsigned char **data);

#endif

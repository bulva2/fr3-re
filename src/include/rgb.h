/* A colour as the UI stores it: bytes in memory order b, g, r, a (FR2's RGB_COLOUR). */
#ifndef RGB_H
#define RGB_H

typedef struct
{
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
} RGB_COLOUR;

#endif

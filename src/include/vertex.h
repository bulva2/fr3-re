/* A transformed vertex of a screen polygon; polygons are lists of these. Type and members are TIR's. Header name is ours. */
#ifndef VERTEX_H
#define VERTEX_H

#define OUTCODE_XMIN 1
#define OUTCODE_YMIN 2
#define OUTCODE_XMAX 4
#define OUTCODE_YMAX 8

typedef struct
{
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
} VERTEX_COLOUR;

typedef struct VERTEX VERTEX;

struct VERTEX
{
	float x;
	float y;
	float z;
	float q;
	float i;
	float j;
	float u;
	float v;
	float u2;
	float v2;
	VERTEX *next_vertex;
	unsigned char outcode;
	unsigned char specular;
	unsigned char fog;
	unsigned char normal_index;
	VERTEX_COLOUR colour1;
	VERTEX_COLOUR colour2;
	int padding_dword_1;
	int padding_dword_2;
};

#endif

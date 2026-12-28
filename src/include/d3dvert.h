/* \modules5\graphics\pc\d3dvert.c and d3d.c: the dynamic vertex and index buffer slots. Header name is ours. */
#ifndef D3DVERT_H
#define D3DVERT_H

typedef struct D3D_BUFFER D3D_BUFFER;

typedef struct
{
	void *methods[12];
	long (__stdcall *Unlock)(D3D_BUFFER *buffer);
} D3D_BUFFER_VTBL;

struct D3D_BUFFER
{
	D3D_BUFFER_VTBL *lpVtbl;
};

/* Pre-transformed vertex, FVF 0x1c4 (XYZRHW, diffuse, specular, one texture coordinate pair). */
typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	unsigned long diffuse;
	unsigned long specular;
	float u;
	float v;
} D3D_VERTEX;

#define D3D_SLOT_VERTICES 0x17a		/* 0x2f40 bytes of D3D_VERTEX */

/* What a slot was filled for (from get_d3d_texture_key). */
typedef struct
{
	int data_0;
	int data_4;
} D3D_SLOT_KEY;

/* A vertex buffer with its index buffer; locked while vertex_data is set. */
typedef struct
{
	int data_0;
	int data_4;
	D3D_SLOT_KEY key;
	int priority;
	int vertex_count;
	int index_count;
	D3D_VERTEX *vertex_data;
	D3D_BUFFER *vertices;
	D3D_BUFFER *indices;
	unsigned short *index_data;
} D3D_BUFFER_SLOT;

extern D3D_BUFFER_SLOT triangle_slots[128];
extern D3D_BUFFER_SLOT point_slots[128];
extern D3D_BUFFER_SLOT line_slots[16];
extern D3D_BUFFER_SLOT *triangle_slot;
extern D3D_BUFFER_SLOT *point_slot;
extern D3D_BUFFER_SLOT *line_slot;
extern D3D_BUFFER *unused_vertex_buffer;

#endif

/* \modules5\graphics\pc\d3dstate.c: the texture and its settings by which vertices are put together. Header name is ours. */
#ifndef D3DKEY_H
#define D3DKEY_H

typedef struct
{
	void *texture;
	unsigned char mipmap_filter;
	unsigned char magnification_filter;
	unsigned char u_address;
	unsigned char v_address;
} D3D_TEXTURE_KEY;

extern void get_d3d_texture_key(D3D_TEXTURE_KEY *key);

#endif

/* \modules5\3d\pc\3dobjtex.c: what a 3D object database knows about its textures. Names and header name are ours. */
#ifndef _3DOBJTEX_H
#define _3DOBJTEX_H

typedef struct
{
	unsigned short missing : 1;
	unsigned short unknown_0_1 : 3;
	unsigned short alpha : 1;
	unsigned short u_clamped : 1;
	unsigned short v_clamped : 1;
	unsigned short bilinear : 1;
	unsigned short reducible : 1;
	unsigned short unknown_0_9 : 1;
	unsigned short unread_flag : 1;
	unsigned short bits_per_pixel_8 : 1;
	unsigned short has_liveries : 1;
	unsigned short unknown_0_13 : 1;
	unsigned short bits_per_pixel_4 : 1;
	unsigned short bits_per_pixel_16 : 1;
	unsigned char number_of_liveries;
	unsigned char livery_index;
} TEXTURE_FLAGS;

typedef struct TEXTURE_INFORMATION
{
	TEXTURE_FLAGS flags;
	int small_palette;
	struct TEXTURE_STRUCT *texture;
} TEXTURE_INFORMATION;

typedef struct TEXTURE_NAME_HASH
{
	int hash;
	int index;
	struct TEXTURE_NAME_HASH *next;
} TEXTURE_NAME_HASH;

#endif

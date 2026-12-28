/* Textures, and the screens that can be drawn into: one struct for both (\modules5\graphics\pc\screens.c and textuser.c make them). Header
   name and the names of the flags are ours. */
#ifndef TEXTURE_H
#define TEXTURE_H

#include <rgb.h>

typedef struct TEXTURE_STRUCT
{
	int format_index;
	unsigned short width;
	unsigned short height;
	unsigned short bits_per_pixel;
	unsigned short locked : 1;
	unsigned short loaded : 1;
	unsigned short flag_2 : 1;
	unsigned short flag_3 : 1;
	unsigned short flag_4 : 1;
	unsigned short render_target : 1;
	unsigned short flag_6 : 1;
	unsigned short has_alpha : 1;
	unsigned short is_surface : 1;
	unsigned short unread_flag : 1;
	unsigned short unused : 1;
	unsigned short u_clamped : 1;
	unsigned short v_clamped : 1;
	unsigned short bilinear : 1;
	unsigned short mipmapped : 1;
	unsigned short cube_map : 1;
	int unused_c;
	void *list_palette;						/* textlist.c */
	int format;
	RGB_COLOUR *palette;
	struct D3D_TEXTURE *texture;
	struct D3D_TEXTURE *surface;
	struct D3D_TEXTURE *zbuffer;
	struct D3D_TEXTURE *cube_texture;
	int lock_level;
	int recreate;
	union
	{
		RGB_COLOUR colour;
		int index;							/* in its 3D object database */
	} id;
	int pitch;
	unsigned char *data;
} TEXTURE;

typedef TEXTURE SCREEN;

#endif

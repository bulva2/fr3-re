/* \modules5\3d\pc\3dscene.c: the shadows that fall on the objects of a scene. Header name is ours. */
#ifndef _3DSCENE_H
#define _3DSCENE_H

#include <matrix.h>
#include <rgb.h>

/* a texture projected onto the geometry; an object has a list of them */
typedef struct SCENE_SHADOW_STRUCT
{
	VIEWPOINT vp;
	VIEWPOINT projection;
	char unknown_80[0x40];
	int texture_id;
	struct TEXTURE_STRUCT *texture;
	int additive;
	int unread_cc;
	RGB_COLOUR colour;
	struct SCENE_SHADOW_STRUCT *next;
} SCENE_SHADOW;

#endif

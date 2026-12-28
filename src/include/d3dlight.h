/* \modules5\graphics\pc\d3dwrap.c: the light and the preloading of textures. Header name is ours. */
#ifndef D3DLIGHT_H
#define D3DLIGHT_H

#include <d3d9.h>
#include <obj3d.h>

extern void set_d3d_light(D3DCOLORVALUE *ambient, D3DCOLORVALUE *diffuse, D3DCOLORVALUE *direction);
extern void preload_d3d_texture(TEXTURE *texture);

#endif

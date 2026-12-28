/* \modules5\graphics\pc\textuser.c: what the 3d objects' texture loader uses. Header name is ours. */
#ifndef TEXTUSER_H
#define TEXTUSER_H

#include <obj3d.h>
#include <rgb.h>

extern int halve_reducible_textures;
extern unsigned char texture_buffer[512 * 512 * 4];

extern void install_rgb_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern void install_rgbx_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern void install_one_bit_alpha_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern void install_alpha_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern TEXTURE *create_texture_map(int width, int height, int type, int levels, int allocate_image, RGB_COLOUR *palette);
extern TEXTURE *create_dxt3_texture_map(int width, int height, int type, int levels);
extern TEXTURE *create_dxt_texture_map(int width, int height, int type, int levels);
extern TEXTURE *create_paletted_texture_map(int width, int height, int type, int levels);
extern int install_texture(TEXTURE *texture, void *image, int image_width, int image_height, int bw);

#endif

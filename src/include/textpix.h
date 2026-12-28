/* src/unnamed/textpix.c: the card's texture pixel formats: masks, shifts and bytes per pixel. Header name is ours. */
#ifndef TEXTPIX_H
#define TEXTPIX_H

#include <vertex.h>

extern unsigned int format5_red_mask;
extern int format5_red_shift;
extern unsigned int format5_green_bits;
extern int format_5_green_shift;
extern unsigned int blue_bit_mask_format_5;
extern int format5_texture_blue_shift;
extern unsigned int texture_format_5_bytes_per_pixel;
extern unsigned int one_bit_alpha_red_mask;
extern int one_bit_alpha_red_bit_shift;
extern unsigned int one_bit_alpha_texture_green_mask;
extern int one_bit_alpha_green_bit_shift;
extern unsigned int one_bit_alpha_format_blue_bit_mask;
extern int alpha_1_bit_blue_shift;
extern unsigned int one_bit_alpha_pixel_bytes;
extern unsigned int one_bit_alpha_alpha_mask;
extern int one_bit_alpha_alpha_shift;
extern unsigned int alpha_texture_red_bit_mask;
extern int alpha_pixel_red_shift;
extern unsigned int alpha_green_mask;
extern int alpha_g_shift;
extern unsigned int translucent_mask_blue;
extern int alpha_blue_shift;
extern unsigned int alpha_bytes;
extern unsigned int alpha_alpha_mask;
extern int alpha_shift_alpha;

extern void initialise_pixel_formats(void);
extern void get_pixel_format(int format, unsigned int *red_mask, int *red_shift, unsigned int *green_mask, int *green_shift,
	unsigned int *blue_mask, int *blue_shift, unsigned int *alpha_mask, int *alpha_shift, unsigned int *bytes_per_pixel);
extern int get_texture_format_pixel_size(int format_index);
extern void draw_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void draw_vertex_list(VERTEX *polygon);
extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void draw_shaded_textured_polygon(VERTEX *polygon);

#endif

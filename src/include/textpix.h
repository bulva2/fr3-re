/* src/unnamed/textpix.c: the card's texture pixel formats: masks, shifts and bytes per pixel. Header name is ours. */
#ifndef TEXTPIX_H
#define TEXTPIX_H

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

#endif

/* \modules5\graphics\pc\line.c (FR2 and TIR have the same file for PS2): lines on a locked 2D surface and as Direct3D
   primitives. Names are FR2's; the ones it doesn't have are ours. Header name is ours. */
#ifndef LINE_H
#define LINE_H

#include <rgb.h>
#include <vector.h>

extern void draw_line(float x1, float y1, float x2, float y2, RGB_COLOUR col);
extern void draw_line_virtual(float x1, float y1, float x2, float y2, RGB_COLOUR col);
extern void draw_thick_line(float fx1, float fy1, float fx2, float fy2, RGB_COLOUR col, float thickness);
extern void draw_double_line(float x1, float y1, float x2, float y2, RGB_COLOUR col);
extern void draw_textured_thick_poly_line(int number_of_points, VECTOR *point_data, RGB_COLOUR col, struct TEXTURE_STRUCT *texture);
extern int clip_2d_line(float *x1, float *y1, float *x2, float *y2);
extern void clip_2d_line_xmin(float *x1, float *y1, float *x2, float *y2);
extern void clip_2d_line_xmax(float *x1, float *y1, float *x2, float *y2);
extern void clip_2d_line_ymin(float *x1, float *y1, float *x2, float *y2);
extern void clip_2d_line_ymax(float *x1, float *y1, float *x2, float *y2);
extern int generate_2d_outcode(float i, float j);

#endif

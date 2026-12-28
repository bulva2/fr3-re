/* \modules5\3d\pc\3dskid.c (TIR's file name; the exe has no path): the vertices of the skid marks and how they are drawn. Header name is
   ours. */
#ifndef _3DSKID_H
#define _3DSKID_H

#include <obj3d.h>
#include <rgb.h>
#include <vector.h>

extern void initialise_skid_vertices(void);
extern void set_skid_texture_v(float v);
extern void set_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right, RGB_COLOUR colour);
extern void move_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right);
extern void skid_system_initialise_pipeline(void);
extern void skid_system_finalise_transfer(void);
extern void set_skid_system_texture(TEXTURE *texture);
extern void skid_system_transfer_points(int first_vertex, int number_of_vertices, float fade_start, float fade_end);
extern void render_skid(int first_vertex, int number_of_triangles);

#endif

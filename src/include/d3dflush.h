/* d3dflush.c: drawing and emptying the dynamic vertex and index buffer slots: triangles (triangle_slots), points (point_slots) and lines
   (line_slots). Header name is ours. */
#ifndef D3DFLUSH_H
#define D3DFLUSH_H

#include <d3dvert.h>

extern void reset_d3d_buffer_slots(void);
extern void flush_current_triangle_slot(void);
extern void flush_triangle_slot(D3D_BUFFER_SLOT *slot);
extern void flush_current_point_slot(void);
extern void flush_point_slot(D3D_BUFFER_SLOT *slot);
extern void flush_current_line_slot(void);
extern void flush_all_d3d_buffer_slots(void);
extern void add_point_indices(int number_of_vertices, int unused);
extern void add_line_indices(void);

#endif

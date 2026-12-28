/* \modules5\graphics\pc\d3d.c: setting up and shutting down the Direct3D 9 device state, its vertex and index buffer pools and the scene
   begin/end calls. Header name is ours. */
#ifndef D3D_H
#define D3D_H

extern int initialise_d3d(void);
extern int begin_d3d_scene(void);
extern int end_d3d_scene(void);
extern void swap_d3d_triangle_slot_priorities(void);

#endif

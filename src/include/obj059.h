/* obj059.c: starting the graphics system, and the beginning and end of a frame. Header name is ours. */
#ifndef OBJ059_H
#define OBJ059_H

extern int initialise_graphics_system(void);
extern void begin_graphics_frame(void);
extern void end_graphics_frame(void);
extern void flip_graphics_frame(void);

#endif

/* debugdrw.c: lines and 3D objects drawn in the world until their time runs out. Header name is ours. */
#ifndef DEBUGDRW_H
#define DEBUGDRW_H

extern void initialise_debug_drawing_system(void);
extern void draw_debug_lines(void);
extern void remove_expired_debug_lines(void);
extern void draw_debug_objects(void);
extern void remove_expired_debug_objects(void);

#endif

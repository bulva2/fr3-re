/* Lines in the 3D scene (src/unnamed/lines3d.c). Header name is ours. */
#ifndef LINES3D_H
#define LINES3D_H

#include <rgb.h>
#include <vector.h>

extern void initialise_3d_lines(void);
extern void deinitialise_3d_lines(void);
extern void reset_3d_lines(void);
extern int add_3d_line(RGB_COLOUR colour, VECTOR *start, VECTOR *end);
extern void render_3d_lines(void);

#endif

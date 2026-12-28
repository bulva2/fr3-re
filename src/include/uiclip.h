/* viewport.c: setting the viewport of the 2D drawing, and which side of it a point is on. Header name is ours. */
#ifndef UICLIP_H
#define UICLIP_H

extern void set_ui_viewport_with_offset(float x1, float y1, float x2, float y2, float x_offset, float y_offset);
extern int get_ui_viewport_outcode(float x, float y);

#endif

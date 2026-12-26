/* Object 244: draws a texture graphic.
   \modules5\ui\ui_draw\uigraph.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48f760
void ui_draw_texture_graphic(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic(x1, y1, x2, y2, graphic, colour);
}

/* Original names and file unknown (names are addresses). */

#include <trackdb.h>

typedef struct
{
	char data_0[0x20];
	int data_20;
	char data_24[0x18];
	int data_3c;
} ITEM_469790;

typedef struct
{
	ITEM_469790 *item;
	int data_4;
} ENTRY_469790;

extern void begin_3d_track_lights(void *p);
extern void render_3d_track_lights(int a, int b);
extern void end_3d_track_lights(void);

// FUNCTION: 0x469790
void draw_3d_track_light_flares(ENTRY_469790 *entries, int count)
{
	int i;

	if (!track_lights.number_of_lights || !track_lights.flare_texture)
		return;
	begin_3d_track_lights(track_lights.flare_texture);
	for (i = 0; i < count; i++)
		render_3d_track_lights(entries[i].item->data_20, entries[i].item->data_3c);
	end_3d_track_lights();
}

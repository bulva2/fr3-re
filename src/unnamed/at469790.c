/* Original names and file unknown (names are addresses). */

#include <trackdb.h>
#include <3dflares.h>

// FUNCTION: 0x469790
void draw_3d_track_light_flares(VISIBLE_SECTOR *sectors, int number_of_sectors)
{
	int i;

	if (!track_lights.number_of_lights || !track_lights.flare_texture)
		return;
	begin_3d_track_lights(track_lights.flare_texture);

	for (i = 0; i < number_of_sectors; i++)
		render_3d_track_lights(sectors[i].sector->number_of_lights, sectors[i].sector->lights);

	end_3d_track_lights();
}

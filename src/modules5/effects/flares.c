#include <flares.h>

#define MAXIMUM_LIGHT_FLARES 1024
#define MAXIMUM_CAR_LIGHT_SLOTS 1024

extern LIGHT_FLARE active_light_flare_buffer[MAXIMUM_LIGHT_FLARES];
extern LIGHT_FLARE **current_3d_flare_list;
const FLARE_DATA flare_database[] =
{
	{ 8, 0, 0, 1, 1, 0, 1, 0.0f, 0.0f },
	{ 4, 0, 0, 0, 1, 0, 0, 0.0f, 0.0f },
	{ 4, 1, 1, 0, 1, 0, 0, 180.0f, 250.0f },
	{ 4, 1, 1, 0, 1, 0, 0, 100.0f, 120.0f },
	{ 0, 0, 1, 0, 0, 1, 0, 40.0f, 200.0f }
};
extern void initialise_3d_flare_system(int number);
extern void deinitialise_3d_flare_system(void);

static int car_lights_used = 1;
static CAR_LIGHT_SLOT car_light_array[MAXIMUM_CAR_LIGHT_SLOTS];
static int flare_count;

// FUNCTION: 0x46ed90
void initialise_light_flares(void)
{
	initialise_3d_flare_system(5);
	reset_light_flares();
}

// FUNCTION: 0x46eda0
void deinitialise_light_flares(void)
{
	deinitialise_3d_flare_system();
}

// FUNCTION: 0x46edb0
void reset_car_light_slots(void)
{
	car_lights_used = 1;
}

// FUNCTION: 0x46edc0
CAR_LIGHT_SLOT *get_car_light_slot(void)
{
	CAR_LIGHT_SLOT *slot = &car_light_array[car_lights_used];

	car_lights_used++;
	return slot;
}

// FUNCTION: 0x46edf0
int get_number_of_car_light_slots(void)
{
	return car_lights_used;
}

// FUNCTION: 0x46ee00
void reset_light_flares(void)
{
	flare_count = 0;
}

// FUNCTION: 0x46ee10
void add_light_flare(int type, VECTOR *position, VECTOR *facing, RGB_COLOUR col, float size, int occlusion_slot)
{
	LIGHT_FLARE *new_flare;

	if (flare_count == MAXIMUM_LIGHT_FLARES)
		return;
	new_flare = &active_light_flare_buffer[flare_count];
	new_flare->world_position = *position;
	new_flare->col = col;
	new_flare->type = type;
	new_flare->next = current_3d_flare_list[type];
	new_flare->size = size;
	new_flare->fixed_size = flare_database[type].fixed_size;
	new_flare->directional = flare_database[type].directional;
	new_flare->distance_fade = flare_database[type].distance_fade;
	new_flare->sample_radius = flare_database[type].sample_radius;
	new_flare->occlude = flare_database[type].occlude;
	new_flare->zbuffer = flare_database[type].zbuffer;
	new_flare->bit5 = flare_database[type].bit5;
	if (new_flare->occlude)
		new_flare->occlusion_slot = occlusion_slot;
	if (new_flare->type == 0)
		new_flare->height = new_flare->world_position.y;
	else
		new_flare->height = 0;
	if (facing)
	{
		new_flare->directional = 1;
		new_flare->facing_vector = *facing;
	}
	else
		new_flare->directional = 0;
	flare_count++;
	current_3d_flare_list[type] = new_flare;
}

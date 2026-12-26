/* Object 268 (file name unknown; \fr3\source\ui): loading the UI scripts and the graphics that all menus share: the key pictures of
   the PC version and one picture for every livery of every car. Names are ours. Original range 0x4a4ed0-0x4a5285. */

#include <string.h>
#include <gamepool.h>
#include <linklist.h>
#include <rgb.h>
#include <safemem.h>
#include <safestr.h>
#include <ui_object.h>
#include <ui_sys.h>

#define SHARED_GRAPHICS_POOL 0x38
#define CAR_GRAPHICS_POOL 0x46
#define NUMBER_OF_CAR_LIVERIES 13
#define ELEMENT_DATA(element) ((void *)((element) + 1))

/* known members only */
typedef struct
{
	unsigned char id;
	unsigned char unknown_1;
	unsigned char number_of_liveries;
	char unknown_3[0x4d];
	char livery_names[NUMBER_OF_CAR_LIVERIES][0x14];
} UI_CAR_DATA;

typedef void *CAR_LIVERY_GRAPHICS[NUMBER_OF_CAR_LIVERIES];

extern LINKED_LIST *get_car_database(void);
extern int get_number_of_items_in_car_database(void);
extern void set_texture_graphic_load_enabled(int flag);
extern void *create_texture_graphic_from_collection(MEMORY_POOL pool, void *collection, char *name);
extern int get_driver_profile_selected_car_livery(int livery, int car_id);
extern int get_valid_car_livery_index_from_car_livery_type(UI_CAR_DATA *car, int livery_type);

CAR_LIVERY_GRAPHICS *car_livery_graphics;
void *pc_key_c_graphic;
void *enter_graphic;
void *escape_graphic;
void *car_matrix_collection;
void *pc_graphics;

// FUNCTION: 0x4a4ed0
void load_ui_graphics(void)
{
	MEMORY_POOL pool = get_game_memory_pool(SHARED_GRAPHICS_POOL);
	int number_of_cars = get_number_of_items_in_car_database();
	LINKED_LIST_ELEMENT *element = get_car_database()->first_element;
	char name[64];

	set_texture_graphic_load_enabled(0);
	read_ui_script_file("ui\\common.ui");
	set_texture_graphic_load_enabled(1);
	pc_graphics = create_texture_graphic_collection(pool, "GRAPHICS\\GAME\\COMMON\\PC\\GRAPHICS", -1, 1);
	enter_graphic = create_texture_graphic_from_collection(pool, pc_graphics, "PCENTER");
	escape_graphic = create_texture_graphic_from_collection(pool, pc_graphics, "PCESCAPE");
	pc_key_c_graphic = create_texture_graphic_from_collection(pool, pc_graphics, "PCKEYC");
	car_livery_graphics = safe_malloc_aligned_memory(get_game_memory_pool(CAR_GRAPHICS_POOL),
		number_of_cars * sizeof(CAR_LIVERY_GRAPHICS), 0);
	memset(car_livery_graphics, 0, number_of_cars * sizeof(CAR_LIVERY_GRAPHICS));
	car_matrix_collection = create_texture_graphic_collection(pool, "GRAPHICS\\GAME\\MATRIX\\GRAPHICS", 1, 1);
	while (element)
	{
		UI_CAR_DATA *car = ELEMENT_DATA(element);
		int livery;

		for (livery = 0; livery < car->number_of_liveries; livery++)
		{
			safe_sprintf(name, sizeof(name), "%s", car->livery_names[livery]);
			car_livery_graphics[car->id][livery] = create_texture_graphic_from_collection(pool, car_matrix_collection, name);
		}
		element = element->next;
	}
	set_texture_graphic_load_enabled(0);
	read_ui_script_file("ui\\graphics.ui");
	read_ui_script_file("ui\\netbkg.ui");
	set_texture_graphic_load_enabled(1);
}

// FUNCTION: 0x4a5070
void destroy_ui_graphics(void)
{
	if (car_livery_graphics)
	{
		int number_of_cars = get_number_of_items_in_car_database();
		int car;
		int livery;

		for (car = 0; car < number_of_cars; car++)
		{
			for (livery = 0; livery < NUMBER_OF_CAR_LIVERIES; livery++)
			{
				if (car_livery_graphics[car][livery])
				{
					destroy_texture_graphic(car_livery_graphics[car][livery]);
					car_livery_graphics[car][livery] = 0;
				}
			}
		}
		safe_free(get_game_memory_pool(CAR_GRAPHICS_POOL), car_livery_graphics);
		car_livery_graphics = 0;
	}
	destroy_texture_graphic_collection(car_matrix_collection);
	if (enter_graphic)
	{
		destroy_texture_graphic(enter_graphic);
		enter_graphic = 0;
	}
	if (escape_graphic)
	{
		destroy_texture_graphic(escape_graphic);
		escape_graphic = 0;
	}
	if (pc_key_c_graphic)
	{
		destroy_texture_graphic(pc_key_c_graphic);
		pc_key_c_graphic = 0;
	}
	if (pc_graphics)
	{
		destroy_texture_graphic_collection(pc_graphics);
		pc_graphics = 0;
	}
}

// FUNCTION: 0x4a5170
void *get_car_graphic(int car_id)
{
	if (car_livery_graphics[car_id][0])
		return car_livery_graphics[car_id][0];
	return 0;
}

// FUNCTION: 0x4a51a0
void *get_car_selected_livery_graphic(UI_CAR_DATA *car, int livery)
{
	int index = get_valid_car_livery_index_from_car_livery_type(car, get_driver_profile_selected_car_livery(livery, car->id));

	if (car_livery_graphics[car->id][index])
		return car_livery_graphics[car->id][index];
	return 0;
}

// FUNCTION: 0x4a51f0
void *get_car_livery_graphic(int car_id, int livery)
{
	void *graphic = 0;

	if (car_livery_graphics[car_id][livery])
		graphic = car_livery_graphics[car_id][livery];
	return graphic;
}

// FUNCTION: 0x4a5230
void *get_enter_graphic(void)
{
	return enter_graphic;
}

// FUNCTION: 0x4a5240
void *get_escape_graphic(void)
{
	return escape_graphic;
}

// FUNCTION: 0x4a5250
void *get_key_c_graphic(void)
{
	return pc_key_c_graphic;
}

/* The file name of a competition's ribbon, and white to draw it with. */
// FUNCTION: 0x4a5260
void get_ribbon_graphic_filename(char *competition, char *filename, RGB_COLOUR *colour)
{
	safe_sprintf(filename, 128, "GRAPHICS\\GAME\\RIBBONS\\%s.PSD", competition + 0x15);
	colour->r = 255;
	colour->g = 255;
	colour->b = 255;
	colour->a = 255;
}

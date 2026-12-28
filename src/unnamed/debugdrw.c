/* The "Debug drawing system". Lines and 3D objects drawn in the world until their time runs out, kept in two
   singly linked lists. Original range 0x42f8b0-0x42fc05; file name unknown, names are ours. */

#include <safemem.h>
#include <frametime.h>
#include <vector.h>

typedef struct
{
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
} RGB_COLOUR;

typedef struct DEBUG_LINE
{
	VECTOR start;
	VECTOR end;
	float end_time;
	RGB_COLOUR colour;
	struct DEBUG_LINE *next;
} DEBUG_LINE;

typedef struct DEBUG_OBJECT
{
	int object;
	VECTOR position;
	VECTOR direction;
	float scale;
	float end_time;
	float alpha;
	struct DEBUG_OBJECT *next;
} DEBUG_OBJECT;

/* As much as is used here of an object in the 3D scene. */
typedef struct
{
	char unknown_00[0x10];
	float orientation[3][4];
	VECTOR position;
	char unknown_50[0x10];
	float scale_x;
	float scale_y;
	float scale_z;
	float unknown_6c;
	unsigned int unknown_flags : 4;
	unsigned int transparent : 1;
	unsigned int unknown_flags_5 : 11;
	unsigned int alpha : 8;
	unsigned int unknown_flags_24 : 8;
} OBJECT_3D_INSTANCE;

extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void get_4d_matrix_from_unit_vector_and_roll(float orientation[3][4], VECTOR *direction, float roll);
extern int get_object_3d_id_from_name(int object, char *name);
extern OBJECT_3D_INSTANCE *create_temporary_3d_object_instance(int object);
extern void insert_object_into_3d_scene(OBJECT_3D_INSTANCE *instance);
extern int add_3d_line(RGB_COLOUR colour, VECTOR *start, VECTOR *end);

void draw_debug_object(VECTOR *position, VECTOR *direction, int object, float scale, float alpha);

MEMORY_POOL debug_drawing_memory_pool = NO_MEMORY_POOL;
DEBUG_LINE *debug_lines = 0;
DEBUG_OBJECT *debug_objects = 0;

// FUNCTION: 0x42f8b0
void initialise_debug_drawing_system(void)
{
	debug_drawing_memory_pool = create_memory_pool("Debug drawing system");
}

// FUNCTION: 0x42f8c0
void add_debug_line(VECTOR *start, VECTOR *end, RGB_COLOUR *colour)
{
	DEBUG_LINE *line = safe_malloc_aligned_memory(debug_drawing_memory_pool, sizeof(DEBUG_LINE), 0);

	line->start = *start;
	line->end = *end;
	line->next = debug_lines;
	line->colour = *colour;
	line->end_time = get_time_in_milliseconds() + 0.001f;
	debug_lines = line;
}

// FUNCTION: 0x42f930
void draw_debug_lines(void)
{
	DEBUG_LINE *next = debug_lines;

	while (next)
	{
		DEBUG_LINE *line = next;
		VECTOR start;
		VECTOR end;
		RGB_COLOUR colour;

		next = line->next;
		start.x = line->start.x;
		start.y = line->start.y;
		start.z = line->start.z;
		start.w = line->start.w;
		end.x = line->end.x;
		end.y = line->end.y;
		end.z = line->end.z;
		end.w = line->end.w;
		colour.r = line->colour.r;
		colour.g = line->colour.g;
		colour.b = line->colour.b;
		colour.a = line->colour.a;
		add_3d_line(colour, &start, &end);
	}
}

// FUNCTION: 0x42f9b0
void remove_expired_debug_lines(void)
{
	DEBUG_LINE *next = debug_lines;
	DEBUG_LINE *prev = 0;

	while (next)
	{
		DEBUG_LINE *line = next;

		next = line->next;
		if (get_time_in_milliseconds() > line->end_time)
		{
			if (prev)
				prev->next = line->next;
			else
				debug_lines = line->next;
			safe_free(debug_drawing_memory_pool, line);
		}
		else
			prev = line;
	}
}

// FUNCTION: 0x42fa20
void add_debug_object(int object, char *name, VECTOR *position, VECTOR *direction, float scale, float seconds, float alpha)
{
	DEBUG_OBJECT *debug_object;

	if (vector_xyz_sqr_magnitude(direction) == 0.0f)
		return;
	debug_object = safe_malloc_aligned_memory(debug_drawing_memory_pool, sizeof(DEBUG_OBJECT), 0);
	debug_object->object = get_object_3d_id_from_name(object, name);
	debug_object->position = *position;
	debug_object->direction = *direction;
	debug_object->scale = scale;
	debug_object->next = debug_objects;
	debug_object->end_time = get_time_in_milliseconds() + seconds * 1000.0f;
	debug_object->alpha = alpha;
	debug_objects = debug_object;
}

// FUNCTION: 0x42fac0
void draw_debug_objects(void)
{
	DEBUG_OBJECT *next = debug_objects;

	while (next)
	{
		DEBUG_OBJECT *debug_object = next;

		next = debug_object->next;
		draw_debug_object(&debug_object->position, &debug_object->direction, debug_object->object, debug_object->scale,
			debug_object->alpha);
	}
}

// FUNCTION: 0x42faf0
void remove_expired_debug_objects(void)
{
	DEBUG_OBJECT *next = debug_objects;
	DEBUG_OBJECT *prev = 0;

	while (next)
	{
		DEBUG_OBJECT *debug_object = next;

		next = debug_object->next;
		if (get_time_in_milliseconds() > debug_object->end_time)
		{
			if (prev)
				prev->next = debug_object->next;
			else
				debug_objects = debug_object->next;
			safe_free(debug_drawing_memory_pool, debug_object);
		}
		else
			prev = debug_object;
	}
}

// FUNCTION: 0x42fb60
void draw_debug_object(VECTOR *position, VECTOR *direction, int object, float scale, float alpha)
{
	OBJECT_3D_INSTANCE *instance = create_temporary_3d_object_instance(object);

	if (instance)
	{
		VECTOR normal;

		if (alpha > 0.0f)
		{
			instance->transparent = 1;
			instance->alpha = alpha * 255.0f;
		}
		else
		{
			instance->transparent = 0;
			instance->alpha = 0;
		}
		vector_xyz_safe_normalise_function(&normal, direction);
		get_4d_matrix_from_unit_vector_and_roll(instance->orientation, &normal, 0.0f);
		instance->position.x = position->x;
		instance->position.y = position->y;
		instance->position.z = position->z;
		instance->scale_x = scale;
		instance->scale_y = scale;
		instance->scale_z = scale;
		insert_object_into_3d_scene(instance);
	}
}

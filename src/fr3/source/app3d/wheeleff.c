/* \fr3\source\app3d\wheeleff.c: skid marks, smoke and dust of the wheels of a car. Original range 0x517b50-0x51a193. Names are
   FR2's where it has them. */

#include <string.h>
#include <math.h>
#include <debug.h>
#include <safemem.h>
#include <gamepool.h>
#include <vector.h>
#include <rgb.h>
#include <obj3d.h>
#include <gameflow.h>
#include <wheeleff.h>
#include <partsys.h>
#include <colour.h>
#include "../database/surface.h"
#include <matrix.h>

#define WHEEL_EFFECT_MEMORY_POOL 3
#define CLAMP(x, min, max) ((min) > (x) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define VECTOR_COPY(result, v) ((result).x = (v).x, (result).y = (v).y, (result).z = (v).z, (result).w = (v).w)
#define VECTOR_SCALE(result, v, scale) ((result).x = (scale) * (v).x, (result).y = (scale) * (v).y, \
	(result).z = (scale) * (v).z, (result).w = (scale) * (v).w)
#define VECTOR_SCALE2(result, v, scale) ((result).x = (v).x * (scale), (result).y = (v).y * (scale), \
	(result).z = (v).z * (scale), (result).w = (v).w * (scale))
#define VECTOR_ADD(result, a, b) ((result).x = (a).x + (b).x, (result).y = (a).y + (b).y, \
	(result).z = (a).z + (b).z, (result).w = (a).w + (b).w)
#define VECTOR_NEGATE(result, v) ((result).x = -(v).x, (result).y = -(v).y, (result).z = -(v).z, (result).w = -(v).w)

/* a random number from 0 to 1 */
#define PARTICLE_RANDOM (random_number = (random_number * 0x196611 + 0x3c6ef35f) & 0xffff, (float)random_number * (1.0f / 65536.0f))

enum TYREMARK_TYPES
{
	TYREMARK_TYPE_NONE,
	TYREMARK_TYPE_SKID,
	TYREMARK_TYPE_DENT
};

enum SURFACE_MATERIALS
{
	SURFACE_MATERIAL_INVALID,
	SURFACE_MATERIAL_CONCRETE,
	SURFACE_MATERIAL_DRYGRASS,
	SURFACE_MATERIAL_FOLIAGE,
	SURFACE_MATERIAL_GRASS,
	SURFACE_MATERIAL_GRAVEL,
	SURFACE_MATERIAL_KERB,
	SURFACE_MATERIAL_LAVAHOT,
	SURFACE_MATERIAL_LAVACOLD,
	SURFACE_MATERIAL_MUDSOFT,
	SURFACE_MATERIAL_MUDHARD,
	SURFACE_MATERIAL_MUDHARD_WET,
	SURFACE_MATERIAL_PAVING,
	SURFACE_MATERIAL_RAILWAY,
	SURFACE_MATERIAL_SANDPACKED,
	SURFACE_MATERIAL_SANDLOOSE,
	SURFACE_MATERIAL_SNOW,
	SURFACE_MATERIAL_STONE,
	SURFACE_MATERIAL_STREAM,
	SURFACE_MATERIAL_TARMAC,
	SURFACE_MATERIAL_WATERFALL,
	SURFACE_MATERIAL_WOOD
};

typedef struct TYREMARK_STRUCT
{
	char data_0[0x54];
	RGB_COLOUR colour;
} TYREMARK;

typedef struct TERRAIN_CACHE_STRUCT
{
	char data_0[0x24];
	float height;
	VECTOR normal;
} TERRAIN_CACHE;

typedef struct
{
	char data_0[0x14];
	void *tyremark_list;
} TRACK_SECTOR;

typedef struct
{
	char data_0[0x30];
	float width;
} TYRE_DATA;

/* where a wheel touches the ground */
typedef struct
{
	VECTOR axle;
	char data_10[0x10];
	VECTOR forward;
	char data_30[0x18];
	float height;
	char data_4c[0x78];
	float spin;
} WHEEL_CONTACT;

typedef struct
{
	char data_0[0x98];
	float ground_height;
	char data_9c[0x60];
	unsigned char collision;
	char data_fd[3];
	WHEEL_CONTACT *contact;
	char data_104[8];
} MODEL_WHEEL;

typedef struct
{
	char data_0[0x1ac];
	void *sound;
	TYRE_DATA *tyres[3];		/* front at 1, rear at 2 */
} CAR_PARTS;

typedef struct
{
	char data_0[0x5d0];
	VECTOR velocity;
} CAR_MODEL_PHYSICS;

typedef struct
{
	char data_0[2];
	unsigned char particles_enabled;
	char data_3[9];
	ENTITY *en;
	char data_10[0x1c];
	CAR_MODEL_PHYSICS *physics;
	char data_30[0x6c];
	MODEL_WHEEL *wheels;
} CAR_MODEL;

typedef struct
{
	CAR_MODEL *model;
	char data_4[0xd];
	signed char gear;
	char data_12[0x22];
	float brake;
	float hand_brake;
	char data_3c[8];
	float steering;
	char data_48[0x38];
	float clutch;
	char data_84[8];
	float rpm;
} CAR_MODEL_STATE;

typedef struct
{
	char data_0[0x30];
	VECTOR ambient;
	VECTOR diffuse;
} INSTANCE_LIGHT;

typedef struct
{
	char data_0[0x70];
	unsigned char flags;
	char data_71[3];
	INSTANCE_LIGHT *light;
} INSTANCE_3D;

typedef struct
{
	struct
	{
		struct
		{
			char data_0[0x10];
			VECTOR position;
		} *object;
	} *part;
	char data_4[0x18];
} CAR_WHEEL_PART;

/* known members of a car's data (CAR_ENTITY in ent_data.h) */
typedef struct
{
	char data_0[0x14];
	VIEWPOINT viewpoint;
	char data_54[0x2c];
	int data_80;
	char data_84[0x3c];
	CAR_MODEL_STATE *model;
	INSTANCE_3D *instance;
	object_3d_id_number object_id;
	char data_cc[0x13c];
	CAR_PARTS *parts;
	char data_20c[0x74];
	WHEEL_EFFECT_DATA *wheel_effects;
	char data_284[4];
	CAR_WHEEL_PART wheel_parts[NUMBER_OF_WHEELS];
} CAR_EFFECT_ENTITY;

typedef struct
{
	ENTITY *en;
	CAR_MODEL_STATE *car;
	VECTOR position;
	VECTOR direction;
	RGB_COLOUR vertex_colour;
	RGB_COLOUR texture_colour;
	int index;
	int surface_type;
	int collision;
	WHEEL_EFFECT_DATA *wheel_effect_info;
	TYRE_DATA *tyre_data;
	void *sound;
	float spin;
	float speed;
	float slip_lat;
	float slip_long;
	int active;
} WHEEL_EFFECT_WORK;

extern int data_8f20b0[];		/* the surface type of each texture */

extern VECTOR *vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern RGB_COLOUR func_418040(TEXTURE *texture);
extern float *get_object_3d_collision_bounds(object_3d_id_number id);
extern void set_skid_texture_v(float alpha);
extern TRACK_SECTOR *get_track_sector_from_position(float x, float z);
extern VECTOR get_track_light_direction(void);
extern RGB_COLOUR get_track_light_ambient_colour(void);
extern RGB_COLOUR get_track_light_diffuse_colour(void);
extern TERRAIN_CACHE *create_3d_ground_elevation_cache(MEMORY_POOL pool);
extern void destroy_3d_ground_elevation_cache(MEMORY_POOL pool, TERRAIN_CACHE *terrain_cache);
extern object_3d_id_number get_3d_ground_last_elevation_system_texture(TERRAIN_CACHE *terrain_cache);
extern RGB_COLOUR get_3d_ground_last_elevation_vertex_colour(TERRAIN_CACHE *terrain_cache);
extern void get_3d_ground_elevation(VECTOR position, int unused1, float *height, VECTOR *normal, TERRAIN_CACHE *terrain_cache);
extern void *get_particle_effect_type(char *name);
extern void func_46d240(VECTOR *position, VECTOR *velocity);
extern void *create_particle_emitter(char *name, int number_of_types);
extern void *add_particle_emitter_type(void *emitter, void *type);
extern void destroy_particle_emitter(void *emitter);
extern void reset_particle_emitter(void *emitter);
extern void particle_emitter_enable(void *emitter);
extern void particle_emitter_set_velocity(void *emitter, VECTOR *velocity);
extern void particle_emitter_set_rate(void *emitter, float rate);
extern void particle_emitter_set_life(void *emitter, int index, float size);
extern void particle_emitter_set_position(void *emitter, VECTOR *position);
extern void particle_emitter_set_colour(void *emitter, int index, RGB_COLOUR start_colour, RGB_COLOUR end_colour, int x);
extern void particle_emitter_set_growth(void *emitter, int height);
extern int get_tyremark_surface_wheel_effect(int surface_type, int skidding);
extern TYREMARK *add_to_tyremark(TYREMARK *skid, VECTOR *left, VECTOR *right, RGB_COLOUR colour);
extern void move_tyremark(TYREMARK *skid, VECTOR *left, VECTOR *right);
extern TYREMARK *start_tyremark(int type, VECTOR *position, RGB_COLOUR colour, void *list);
extern float get_car_wheel_longitudinal_slip_value(CAR_MODEL_STATE *car, int wheel);
extern float get_car_wheel_lateral_slip_value(CAR_MODEL_STATE *car, int wheel);

VIEWPOINT *car_attitude;
WHEEL_EFFECT_WORK wheels[NUMBER_OF_WHEELS];

void update_wheel_tyremark(WHEEL_EFFECT_WORK *wheel, int effect_id);
RGB_COLOUR get_particle_effect_light_modified_colour(ENTITY *en, RGB_COLOUR input_colour, float bias);
void update_wheel_smoke_strength(WHEEL_EFFECT_WORK *wheel, float delta_time);
void emit_wheel_smoke(WHEEL_EFFECT_WORK *wheel);
void emit_wheel_grass(WHEEL_EFFECT_WORK *wheel);
void emit_wheel_snow(WHEEL_EFFECT_WORK *wheel, int main_wheel);
void emit_wheel_mud(WHEEL_EFFECT_WORK *wheel, int main_wheel);
void emit_wheel_sand(WHEEL_EFFECT_WORK *wheel, int main_wheel);
void emit_wheel_stream(WHEEL_EFFECT_WORK *wheel);
void emit_wheel_leaves(WHEEL_EFFECT_WORK *wheel);
int get_wheel_surface_type_colour(TERRAIN_CACHE *terrain_cache, RGB_COLOUR *texture_col, RGB_COLOUR *vertex_col);
void set_tyremark_light(VECTOR *direction);
void start_new_wheel_effect(WHEEL_EFFECT_DATA *wheel_effect_info, VECTOR left, VECTOR right, int effect_id, RGB_COLOUR colour);
void stop_current_wheel_effect(WHEEL_EFFECT_DATA *wheel_effect_info, VECTOR left, VECTOR right);
void add_to_current_wheel_effect(WHEEL_EFFECT_DATA *wheel_effect_info, VECTOR left, VECTOR right, RGB_COLOUR colour);
RGB_COLOUR get_tyremark_colour(int effect_id, RGB_COLOUR colour);
RGB_COLOUR get_smoke_colour(RGB_COLOUR colour);
int get_mud_height(CAR_MODEL_STATE *car);

// FUNCTION: 0x517bb0
void update_car_wheel_effects(ENTITY *car_en)
{
	CAR_EFFECT_ENTITY *raw;
	int count;
	VECTOR direction;
	VECTOR *car_position;
	int particles_enabled;
	CAR_MODEL_STATE *car;
	VECTOR velocity;
	void *sound;
	int surface_type;
	float speed;
	int main_wheel;
	float delta_time;
	int axle;

	for (count = 0; count < NUMBER_OF_WHEELS; count++)
		wheels[count].active = 0;
	car = ((CAR_EFFECT_ENTITY *)car_en->data)->model;
	raw = car_en->data;
	particles_enabled = car->model->particles_enabled;
	car_position = &raw->viewpoint.position;
	car_attitude = &raw->viewpoint;
	VECTOR_COPY(velocity, car->model->physics->velocity);
	speed = vector_xyz_magnitude(&velocity);
	delta_time = game_delta_time;
	vector_xyz_safe_normalise_given_magnitude_function(&direction, &velocity, speed);
	main_wheel = (int)(PARTICLE_RANDOM * 3.0f) + 2;
	sound = ((CAR_EFFECT_ENTITY *)car->model->en->data)->parts->sound;
	for (count = 0; count < NUMBER_OF_WHEELS; count++)
	{
		WHEEL_EFFECT_WORK *current_wheel = &wheels[count];
		WHEEL_EFFECT_DATA *wheel_effect_info = &raw->wheel_effects[count];
		RGB_COLOUR texture_colour;
		RGB_COLOUR vertex_colour;
		float height;
		TERRAIN_CACHE *terrain_cache;
		VECTOR normal;
		VECTOR position;
		int collision;

		terrain_cache = wheel_effect_info->terrain_cache;
		multiply_3d_matrix_vector(&position, car_attitude, &raw->wheel_parts[count].part->object->position);
		VECTOR_ADD(position, position, *car_position);
		position.y = car->model->wheels[count].ground_height;
		get_3d_ground_elevation(position, 0, &height, &normal, terrain_cache);
		surface_type = get_wheel_surface_type_colour(terrain_cache, &texture_colour, &vertex_colour);
		if (surface_type)
		{
			vertex_colour.r = (unsigned char)(texture_colour.r * vertex_colour.r * (1.0f / 255.0f));
			vertex_colour.g = (unsigned char)(texture_colour.g * vertex_colour.g * (1.0f / 255.0f));
			vertex_colour.b = (unsigned char)(texture_colour.b * vertex_colour.b * (1.0f / 255.0f));
			collision = car->model->wheels[count].collision;
			axle = count >= 2 ? 2 : 1;
			VECTOR_COPY(current_wheel->position, position);
			VECTOR_COPY(current_wheel->direction, direction);
			current_wheel->car = car;
			current_wheel->index = count;
			current_wheel->en = car_en;
			current_wheel->wheel_effect_info = wheel_effect_info;
			current_wheel->surface_type = surface_type;
			current_wheel->tyre_data = ((CAR_EFFECT_ENTITY *)car_en->data)->parts->tyres[axle];
			current_wheel->sound = sound;
			current_wheel->speed = speed;
			current_wheel->spin = (float)fabs(car->model->wheels[count].contact->spin);
			current_wheel->slip_lat = get_car_wheel_lateral_slip_value(car, count);
			current_wheel->slip_long = get_car_wheel_longitudinal_slip_value(car, count);
			current_wheel->collision = collision;
			current_wheel->vertex_colour = vertex_colour;
			current_wheel->texture_colour = texture_colour;
			current_wheel->active = 1;
		}
	}
	if (particles_enabled)
		for (count = 0; count < NUMBER_OF_WHEELS; count++)
		{
			WHEEL_EFFECT_WORK *current_wheel = &wheels[count];

			if (current_wheel->active)
			{
				int skidding = 0;
				int effect_id;

				if (current_wheel->speed > 0.3f && (current_wheel->slip_long > 0.9f || current_wheel->slip_lat > 0.25f))
					skidding = 1;
				effect_id = get_tyremark_surface_wheel_effect(current_wheel->surface_type, skidding);
				if (effect_id == TYREMARK_TYPE_DENT && current_wheel->speed < 4.0f && !skidding)
					effect_id = TYREMARK_TYPE_NONE;
				update_wheel_tyremark(current_wheel, current_wheel->collision ? effect_id : TYREMARK_TYPE_NONE);
			}
		}
	for (count = 0; count < NUMBER_OF_WHEELS; count++)
	{
		WHEEL_EFFECT_WORK *current_wheel = &wheels[count];

		if (current_wheel->active)
		{
			if (particles_enabled)
				update_wheel_smoke_strength(current_wheel, delta_time);
			reset_particle_emitter(current_wheel->wheel_effect_info->emitter);
		}
	}
	if (particles_enabled)
		for (count = 0; count < NUMBER_OF_WHEELS; count++)
		{
			WHEEL_EFFECT_WORK *current_wheel = &wheels[count];

			if (current_wheel->active)
			{
				if (!current_wheel->collision)
					continue;
				if (((CAR_EFFECT_ENTITY *)current_wheel->en->data)->data_80)
				{
					int material = get_database_track_surface_info_data(current_wheel->surface_type)->material;

					switch (material)
					{
						case SURFACE_MATERIAL_INVALID:
						case SURFACE_MATERIAL_LAVAHOT:
						case SURFACE_MATERIAL_LAVACOLD:
						case SURFACE_MATERIAL_RAILWAY:
						case SURFACE_MATERIAL_WOOD:
							break;
						case SURFACE_MATERIAL_FOLIAGE:
							emit_wheel_leaves(current_wheel);
							break;
						case SURFACE_MATERIAL_DRYGRASS:
						case SURFACE_MATERIAL_GRASS:
							emit_wheel_grass(current_wheel);
							break;
						case SURFACE_MATERIAL_CONCRETE:
						case SURFACE_MATERIAL_KERB:
						case SURFACE_MATERIAL_PAVING:
						case SURFACE_MATERIAL_STONE:
						case SURFACE_MATERIAL_TARMAC:
							emit_wheel_smoke(current_wheel);
							break;
						case SURFACE_MATERIAL_GRAVEL:
						case SURFACE_MATERIAL_MUDSOFT:
						case SURFACE_MATERIAL_MUDHARD:
						case SURFACE_MATERIAL_MUDHARD_WET:
							emit_wheel_mud(current_wheel, main_wheel);
							break;
						case SURFACE_MATERIAL_SANDPACKED:
						case SURFACE_MATERIAL_SANDLOOSE:
							emit_wheel_sand(current_wheel, main_wheel);
							break;
						case SURFACE_MATERIAL_SNOW:
							emit_wheel_snow(current_wheel, main_wheel);
							break;
						case SURFACE_MATERIAL_STREAM:
						case SURFACE_MATERIAL_WATERFALL:
							emit_wheel_stream(current_wheel);
							break;
						default:
#line 553 "\fr3\source\app3d\wheeleff.c"
							set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown surface type %d", material);
							break;
					}
				}
			}
		}
	for (count = 0; count < NUMBER_OF_WHEELS; count++)
	{
		WHEEL_EFFECT_WORK *current_wheel = &wheels[count];

		current_wheel->active = 0;
	}
}

// FUNCTION: 0x5180e0
void update_wheel_tyremark(WHEEL_EFFECT_WORK *wheel, int effect_id)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	CAR_MODEL *model;
	VECTOR forward;
	float strength;
	VECTOR left;
	VECTOR axle;
	float y;
	int index;
	CAR_MODEL_STATE *car;
	float width_scale;
	float height;
	VECTOR normal;
	float width;
	VECTOR side;
	VECTOR right;

	if (effect_id || wheel_effect_info->status)
	{
		if (effect_id == TYREMARK_TYPE_DENT)
		{
			axle.x = wheel->direction.x;
			axle.y = 0.0f;
			axle.z = wheel->direction.z;
			axle.w = 0.0f;
			width_scale = 0.6f;
			set_tyremark_light(&axle);
		}
		else
		{
			set_skid_texture_v(0.5f);
			width_scale = 0.5f;
		}
		car = wheel->car;
		index = wheel->index;
		width = width_scale * wheel->tyre_data->width;
		VECTOR_COPY(axle, car->model->wheels[index].contact->axle);
		strength = (float)fabs(vector_xyz_dot_product_function(&wheel->direction, &car->model->wheels[index].contact->forward));
		height = wheel_effect_info->terrain_cache->height;
		VECTOR_COPY(normal, wheel_effect_info->terrain_cache->normal);
		vector_xyz_cross_product_function(&forward, &normal, &axle);
		vector_xyz_cross_product_function(&side, &forward, &normal);
		VECTOR_COPY(right, wheel->position);
		height += 0.02f;
		right.y = height;
		right.x += side.x * -(width * normal.y);
		right.y += side.y * -(width * normal.y);
		right.z += side.z * -(width * normal.y);
		right.w += side.w * -(width * normal.y);
		VECTOR_COPY(left, wheel->position);
		left.y = height;
		left.x += side.x * (width * normal.y);
		left.y += side.y * (width * normal.y);
		left.z += side.z * (width * normal.y);
		left.w += side.w * (width * normal.y);
		if (effect_id)
		{
			if (effect_id != wheel_effect_info->status)
			{
				if (wheel_effect_info->status)
					stop_current_wheel_effect(wheel_effect_info, left, right);
				start_new_wheel_effect(wheel_effect_info, left, right, effect_id, get_tyremark_colour(effect_id, wheel->vertex_colour));
			}
			else
			{
				RGB_COLOUR colour = wheel_effect_info->skid->colour;

				if (effect_id == TYREMARK_TYPE_SKID)
					colour.a = (unsigned char)((PARTICLE_RANDOM * 64.0f + 96.0f) * strength);
				else
					colour.a = (unsigned char)(strength * 64.0f);
				add_to_current_wheel_effect(wheel_effect_info, left, right, colour);
			}
		}
		else if (wheel_effect_info->status)
			stop_current_wheel_effect(wheel_effect_info, left, right);
	}
}

// FUNCTION: 0x518450
RGB_COLOUR get_particle_effect_light_modified_colour(ENTITY *en, RGB_COLOUR input_colour, float bias)
{
	float input_blue;
	VECTOR light;
	float input_red;
	float final_blue;
	float light_red;
	float input_green;
	float final_red;
	RGB_COLOUR track_ambient_light;
	RGB_COLOUR track_diffuse_light;
	INSTANCE_3D *inst3d;
	float light_blue;
	float light_green;
	RGB_COLOUR output_colour;
	float final_green;

	inst3d = ((CAR_EFFECT_ENTITY *)en->data)->instance;
	if ((inst3d->flags & 4) == 0)
	{
		track_ambient_light = get_track_light_ambient_colour();
		track_diffuse_light = get_track_light_diffuse_colour();
		light_red = (float)track_ambient_light.r + (float)track_diffuse_light.r;
		light_green = (float)track_ambient_light.g + (float)track_diffuse_light.g;
		light_blue = (float)track_ambient_light.b + (float)track_diffuse_light.b;
		light_red /= 255.0f;
		light_green /= 255.0f;
		light_blue /= 255.0f;
	}
	else
	{
		VECTOR_ADD(light, inst3d->light->diffuse, inst3d->light->ambient);
		light_red = light.x;
		light_green = light.y;
		light_blue = light.z;
	}
	light_red = light_red * (float)input_colour.r;
	light_green = light_green;
	light_green *= (float)input_colour.g;
	light_blue = light_blue;
	light_blue *= (float)input_colour.b;
	light_red = CLAMP(light_red, 0, 255.0f);
	light_green = CLAMP(light_green, 0, 255.0f);
	light_blue = CLAMP(light_blue, 0, 255.0f);
	input_red = (float)input_colour.r;
	input_green = (float)input_colour.g;
	input_blue = (float)input_colour.b;
	final_red = input_red + (light_red - input_red) * bias;
	final_green = input_green + (light_green - input_green) * bias;
	final_blue = input_blue + (light_blue - input_blue) * bias;
	output_colour.r = (unsigned char)final_red;
	output_colour.g = (unsigned char)final_green;
	output_colour.b = (unsigned char)final_blue;
	output_colour.a = input_colour.a;
	return output_colour;
}

// FUNCTION: 0x5186c0
WHEEL_EFFECT_DATA *create_car_wheel_effect_data(void)
{
	MEMORY_POOL pool = get_game_memory_pool(WHEEL_EFFECT_MEMORY_POOL);
	WHEEL_EFFECT_DATA *effect_data = safe_malloc_aligned_memory(pool, sizeof(WHEEL_EFFECT_DATA) * NUMBER_OF_WHEELS, 0);
	int count;

	memset(effect_data, 0, sizeof(WHEEL_EFFECT_DATA) * NUMBER_OF_WHEELS);
	for (count = 0; count < NUMBER_OF_WHEELS; count++)
	{
		void *grass_type;
		void *sand_type;
		void *sand_low_type;
		void *snow_type;
		void *snow_low_type;
		void *mud_type;
		void *mud_low_type;
		void *stream_type;
		void *rubber_type;

		effect_data[count].terrain_cache = create_3d_ground_elevation_cache(pool);
		effect_data[count].emitter = create_particle_emitter("Car Wheel Emitter", 9);
		grass_type = get_particle_effect_type("GRASS");
		sand_type = get_particle_effect_type("SAND");
		sand_low_type = get_particle_effect_type("SAND_LOW");
		snow_type = get_particle_effect_type("SNOW");
		snow_low_type = get_particle_effect_type("SNOW_LOW");
		mud_type = get_particle_effect_type("MUD");
		mud_low_type = get_particle_effect_type("MUD_LOW");
		stream_type = get_particle_effect_type("STREAM");
		rubber_type = get_particle_effect_type("RUBBER");
		effect_data[count].grass_emitter = add_particle_emitter_type(effect_data[count].emitter, grass_type);
		effect_data[count].sand_emitter = add_particle_emitter_type(effect_data[count].emitter, sand_type);
		effect_data[count].sand_low_emitter = add_particle_emitter_type(effect_data[count].emitter, sand_low_type);
		effect_data[count].snow_emitter = add_particle_emitter_type(effect_data[count].emitter, snow_type);
		effect_data[count].snow_low_emitter = add_particle_emitter_type(effect_data[count].emitter, snow_low_type);
		effect_data[count].mud_emitter = add_particle_emitter_type(effect_data[count].emitter, mud_type);
		effect_data[count].mud_low_emitter = add_particle_emitter_type(effect_data[count].emitter, mud_low_type);
		effect_data[count].stream_emitter = add_particle_emitter_type(effect_data[count].emitter, stream_type);
		effect_data[count].rubber_emitter = add_particle_emitter_type(effect_data[count].emitter, rubber_type);
	}
	return effect_data;
}

// FUNCTION: 0x518830
void destroy_car_wheel_effect_data(WHEEL_EFFECT_DATA *wheel_effect_data)
{
	MEMORY_POOL pool = get_game_memory_pool(WHEEL_EFFECT_MEMORY_POOL);
	int count;

	for (count = 0; count < NUMBER_OF_WHEELS; count++)
	{
		destroy_3d_ground_elevation_cache(pool, wheel_effect_data[count].terrain_cache);
		destroy_particle_emitter(wheel_effect_data[count].emitter);
	}
	safe_free(get_game_memory_pool(WHEEL_EFFECT_MEMORY_POOL), wheel_effect_data);
}

// FUNCTION: 0x518880
void reset_car_wheel_effect_data(WHEEL_EFFECT_DATA *wheel_effect_data)
{
	int count;

	for (count = 0; count < NUMBER_OF_WHEELS; count++)
		if (wheel_effect_data[count].emitter)
			reset_particle_emitter(wheel_effect_data[count].emitter);
}

// FUNCTION: 0x5188b0
void update_wheel_smoke_strength(WHEEL_EFFECT_WORK *wheel, float delta_time)
{
	CAR_MODEL_STATE *car = wheel->car;
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	float wheelspin = 0.0f;
	float slide = 0.0f;
	float brake = 0.0f;
	float wheelspin_strength;
	float brake_strength;
	float slide_strength;

	if (wheel->collision)
	{
		if (wheel->speed < 7.0f && car->rpm >= 4500.0f && car->clutch <= 0.0f && car->gear > 0 && car->gear <= 2 &&
			wheel->slip_long > 0.9f)
			wheelspin = 0.9f;
		if (wheel->slip_lat > 0.2f)
		{
			slide = wheel->slip_lat - 0.2f;
			slide *= 5.0f;
			slide *= 0.625f;
			if (wheel->index < 2 && wheel->speed < 10.0f)
				slide *= 0.1f;
		}
	}
	if (wheel->speed > 2.0f)
	{
		if (car->brake > 0.8f)
		{
			if (wheel->index == 0)
				brake = 1.0f + car->steering;
			else if (wheel->index == 1)
				brake = 1.0f - car->steering;
			brake = (car->brake - 0.8f) * 5.0f * brake * 0.6f;
		}
		if (car->hand_brake > 0.95f && wheel->index >= 2)
			brake = MAX(brake, 0.9f);
		if (wheel->speed < 10.0f)
			brake *= (wheel->speed - 2.0f) * 0.125f;
		brake = brake < 0.0f ? 0.0f : brake > 1.0f ? 1.0f : brake;
	}
	wheelspin_strength = wheel_effect_info->smoke_strength;
	slide_strength = wheel_effect_info->smoke_strength;
	brake_strength = wheel_effect_info->smoke_strength;
	if (wheelspin_strength < wheelspin)
	{
		wheelspin_strength += delta_time * 1.5f;
		wheelspin_strength = MIN(wheelspin_strength, wheelspin);
	}
	else
		if (wheelspin_strength > wheelspin)
		{
			wheelspin_strength -= delta_time * 0.25f;
			wheelspin_strength = (wheelspin_strength > wheelspin ? wheelspin_strength : wheelspin);
		}
	if (slide_strength < slide)
	{
		slide_strength += delta_time * 1.75f;
		slide_strength = MIN(slide_strength, slide);
	}
	else if (slide_strength > slide)
	{
		slide_strength = slide_strength - delta_time * 1.0f;
		slide_strength = MAX(slide_strength, slide);
	}
	if (brake_strength < brake)
	{
		brake_strength = brake_strength + delta_time * 1.75f;
		brake_strength = (brake_strength < brake ? brake_strength : brake);
	}
	else if (brake_strength > brake)
	{
		brake_strength -= delta_time * 0.75f;
		brake_strength = (brake_strength > brake ? brake_strength : brake);
	}
	wheel_effect_info->smoke_strength = MAX(wheelspin_strength, slide_strength);
	wheel_effect_info->smoke_strength = (wheel_effect_info->smoke_strength > brake_strength ?
		wheel_effect_info->smoke_strength : brake_strength);
	wheel_effect_info->smoke_strength = (wheel_effect_info->smoke_strength < 1.0f ? wheel_effect_info->smoke_strength : 1.0f);
}

// FUNCTION: 0x518c30
void emit_wheel_smoke(WHEEL_EFFECT_WORK *wheel)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	ENTITY *en = wheel->en;

	if (0.0f < wheel_effect_info->smoke_strength)
	{
		void *emitter = wheel_effect_info->rubber_emitter;
		float spin = wheel->spin * 0.001f;
		float alpha = CLAMP(wheel_effect_info->smoke_strength, 0.0f, 1.0f);
		VECTOR position;
		RGB_COLOUR colour;

		colour.r = 220;
		colour.g = 226;
		colour.b = 238;
		colour.a = (unsigned char)(alpha * alpha * 96.0f);
		if (colour.a > 0)
		{
			RGB_COLOUR end_colour;
			RGB_COLOUR light_colour;
			float width;
			float size;
			VECTOR side;
			VECTOR offset;
			VECTOR velocity;
			VECTOR direction;
			float rate;

			end_colour = light_colour = get_particle_effect_light_modified_colour(en, colour, 0.75f);
			end_colour.a = 0;
			VECTOR_SCALE2(direction, wheel->direction, wheel->speed);
			VECTOR_SCALE2(velocity, car_attitude->zv, -spin * 3.0f);
			velocity.x = velocity.x + 0.2f * direction.x;
			velocity.y = velocity.y + 0.2f * direction.y;
			velocity.z = velocity.z + 0.2f * direction.z;
			velocity.w = velocity.w + 0.2f * direction.w;
			if (wheel->index == 0 || wheel->index == 2)
			{
				velocity.x += (0.5f - PARTICLE_RANDOM * 1.375f) * car_attitude->xv.x;
				velocity.y += (0.5f - PARTICLE_RANDOM * 1.375f) * car_attitude->xv.y;
				velocity.z += (0.5f - PARTICLE_RANDOM * 1.375f) * car_attitude->xv.z;
				velocity.w += (0.5f - PARTICLE_RANDOM * 1.375f) * car_attitude->xv.w;
			}
			else
			{
				velocity.x += (PARTICLE_RANDOM * 1.375f - 0.5f) * car_attitude->xv.x;
				velocity.y += (PARTICLE_RANDOM * 1.375f - 0.5f) * car_attitude->xv.y;
				velocity.z += (PARTICLE_RANDOM * 1.375f - 0.5f) * car_attitude->xv.z;
				velocity.w += (PARTICLE_RANDOM * 1.375f - 0.5f) * car_attitude->xv.w;
			}
			velocity.x += (PARTICLE_RANDOM - 0.5f) * 2.0f * car_attitude->zv.x;
			velocity.y += (PARTICLE_RANDOM - 0.5f) * 2.0f * car_attitude->zv.y;
			velocity.z += (PARTICLE_RANDOM - 0.5f) * 2.0f * car_attitude->zv.z;
			velocity.w += (PARTICLE_RANDOM - 0.5f) * 2.0f * car_attitude->zv.w;
			velocity.y = 0.0f;
			VECTOR_COPY(position, wheel->position);
			position.y += 0.08f;
			if (wheel->speed <= 7.5f)
			{
				rate = 8.0f;
				size = 2.0f;
			}
			else if (wheel->speed >= 45.0f)
			{
				rate = 100.0f;
				size = 1.0f;
			}
			else
			{
				float t = (wheel->speed - 7.5f) * (1.0f / 37.5f);

				rate = t * 92.0f + 8.0f;
				size = t * -1.0f + 2.0f;
			}
			size += PARTICLE_RANDOM * (size * 0.4f);
			offset.x = PARTICLE_RANDOM * wheel->tyre_data->width * car_attitude->xv.x;
			offset.y = PARTICLE_RANDOM * wheel->tyre_data->width * car_attitude->xv.y;
			offset.z = PARTICLE_RANDOM * wheel->tyre_data->width * car_attitude->xv.z;
			offset.w = PARTICLE_RANDOM * wheel->tyre_data->width * car_attitude->xv.w;
			VECTOR_ADD(position, position, offset);
			VECTOR_SCALE2(side, car_attitude->xv, wheel->tyre_data->width * 0.5f);
			position.x -= side.x;
			position.y -= side.y;
			position.z -= side.z;
			position.w -= side.w;
			particle_emitter_enable(emitter);
			particle_emitter_set_position(emitter, &position);
			particle_emitter_set_velocity(emitter, &velocity);
			particle_emitter_set_colour(emitter, 0, end_colour, light_colour, 1);
			particle_emitter_set_rate(emitter, rate);
			particle_emitter_set_life(emitter, 0, size);
		}
	}
}

// FUNCTION: 0x5192c0
void emit_wheel_grass(WHEEL_EFFECT_WORK *wheel)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	void *emitter;
	RGB_COLOUR colour;
	VECTOR position;
	VECTOR velocity;

	if (wheel->speed < 4.0f || wheel->spin < 20.0f)
		return;
	emitter = wheel_effect_info->grass_emitter;
	particle_emitter_enable(emitter);
	colour = wheel->texture_colour;
	colour.a = 200;
	VECTOR_COPY(position, wheel->position);
	VECTOR_SCALE(velocity, car_attitude->zv, -2.5f);
	velocity.y = 2.0f;
	particle_emitter_set_position(emitter, &position);
	particle_emitter_set_velocity(emitter, &velocity);
	particle_emitter_set_colour(emitter, 0, colour, colour, 0);
}

// FUNCTION: 0x519380
void emit_wheel_snow(WHEEL_EFFECT_WORK *wheel, int main_wheel)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	VECTOR position;
	VECTOR velocity;
	VECTOR side;

	if (wheel->speed < 4.0f || wheel->spin < 20.0f)
		return;
	if (main_wheel == wheel->index)
	{
		void *emitter = wheel_effect_info->snow_emitter;
		RGB_COLOUR colour;
		RGB_COLOUR start_colour;
		RGB_COLOUR end_colour;

		particle_emitter_enable(emitter);
		colour = get_smoke_colour(wheel->vertex_colour);
		colour = get_particle_effect_light_modified_colour(wheel->en, colour, 0.75f);
		colour = scale_rgb_colour(colour, 1.4f);
		VECTOR_COPY(position, wheel->position);
		VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
		particle_emitter_set_position(emitter, &position);
		particle_emitter_set_velocity(emitter, &velocity);
		particle_emitter_set_colour(emitter, 0, colour, colour, 0);
	}
	else
	{
		void *emitter = wheel_effect_info->snow_low_emitter;
		RGB_COLOUR colour;
		RGB_COLOUR start_colour;
		RGB_COLOUR end_colour;

		particle_emitter_enable(emitter);
		VECTOR_COPY(position, wheel->position);
		VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
		colour = get_smoke_colour(wheel->vertex_colour);
		colour = get_particle_effect_light_modified_colour(wheel->en, colour, 0.75f);
		start_colour = scale_rgb_colour(colour, 1.4f);
		end_colour = start_colour;
		if (wheel->index < 2)
		{
			if (wheel->index & 1)
				VECTOR_SCALE2(side, car_attitude->xv, wheel->speed * 0.1f);
			else
				VECTOR_SCALE2(side, car_attitude->xv, -wheel->speed * 0.1f);
			VECTOR_ADD(velocity, velocity, side);
		}
		particle_emitter_set_position(emitter, &position);
		particle_emitter_set_velocity(emitter, &velocity);
		particle_emitter_set_colour(emitter, 0, start_colour, end_colour, 0);
	}
}

// FUNCTION: 0x519580
void emit_wheel_mud(WHEEL_EFFECT_WORK *wheel, int main_wheel)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	VECTOR position;
	VECTOR velocity;
	VECTOR side;

	if (wheel->speed < 4.0f || wheel->spin < 20.0f)
		return;
	if (main_wheel == wheel->index)
	{
		void *emitter = wheel_effect_info->mud_emitter;
		RGB_COLOUR start_colour3;
		RGB_COLOUR end_colour;
		RGB_COLOUR start_colour;
		RGB_COLOUR start_colour2;
		RGB_COLOUR end_colour2;
		RGB_COLOUR colour;
		RGB_COLOUR end_colour3;

		particle_emitter_enable(emitter);
		VECTOR_COPY(position, wheel->position);
		VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
		end_colour = get_smoke_colour(wheel->vertex_colour);
		colour = get_particle_effect_light_modified_colour(wheel->en, end_colour, 0.75f);
		start_colour = colour;
		end_colour = colour;
		start_colour2 = scale_rgb_colour(end_colour, 0.95f);
		end_colour3 = scale_rgb_colour(end_colour, 1.05f);
		start_colour3 = end_colour3;
		end_colour2 = start_colour2;
		particle_emitter_set_position(emitter, &position);
		particle_emitter_set_velocity(emitter, &velocity);
		particle_emitter_set_colour(emitter, 0, start_colour, end_colour, 0);
		particle_emitter_set_colour(emitter, 1, start_colour2, end_colour2, 0);
		particle_emitter_set_colour(emitter, 2, start_colour3, end_colour3, 0);
		if (wheel->index < 2)
			particle_emitter_set_growth(emitter, 0);
		else
			particle_emitter_set_growth(emitter, get_mud_height(wheel->car));
	}
	else
	{
		void *emitter = wheel_effect_info->mud_low_emitter;
		RGB_COLOUR start_colour3;
		RGB_COLOUR end_colour3;
		RGB_COLOUR end_colour;
		RGB_COLOUR start_colour2;
		RGB_COLOUR start_colour;
		RGB_COLOUR colour;
		RGB_COLOUR end_colour2;

		particle_emitter_enable(emitter);
		VECTOR_COPY(position, wheel->position);
		VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
		colour = get_smoke_colour(wheel->vertex_colour);
		end_colour = get_particle_effect_light_modified_colour(wheel->en, colour, 0.75f);
		start_colour2 = scale_rgb_colour(end_colour, 0.95f);
		start_colour3 = scale_rgb_colour(end_colour, 1.05f);
		end_colour3 = start_colour3;
		end_colour2 = start_colour2;
		start_colour = end_colour;
		if (wheel->index < 2)
		{
			if (wheel->index & 1)
				VECTOR_SCALE2(side, car_attitude->xv, wheel->speed * 0.1f);
			else
				VECTOR_SCALE2(side, car_attitude->xv, -wheel->speed * 0.1f);
			VECTOR_ADD(velocity, velocity, side);
		}
		particle_emitter_set_position(emitter, &position);
		particle_emitter_set_velocity(emitter, &velocity);
		particle_emitter_set_colour(emitter, 0, end_colour, start_colour, 0);
		particle_emitter_set_colour(emitter, 1, start_colour2, end_colour2, 0);
		particle_emitter_set_colour(emitter, 2, start_colour3, end_colour3, 0);
		if (wheel->index < 2)
			particle_emitter_set_growth(emitter, 0);
		else
			particle_emitter_set_growth(emitter, get_mud_height(wheel->car));
	}
}

// FUNCTION: 0x519840
void emit_wheel_sand(WHEEL_EFFECT_WORK *wheel, int main_wheel)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	VECTOR position;
	VECTOR velocity;
	VECTOR side;

	if (wheel->speed < 4.0f || wheel->spin < 20.0f)
		return;
	if (main_wheel == wheel->index)
	{
		void *emitter = wheel_effect_info->sand_emitter;
		RGB_COLOUR colour;
		RGB_COLOUR start_colour;
		RGB_COLOUR end_colour;

		particle_emitter_enable(emitter);
		colour = get_smoke_colour(wheel->vertex_colour);
		colour = get_particle_effect_light_modified_colour(wheel->en, colour, 0.75f);
		colour = scale_rgb_colour(colour, 1.4f);
		VECTOR_COPY(position, wheel->position);
		VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
		particle_emitter_set_position(emitter, &position);
		particle_emitter_set_velocity(emitter, &velocity);
		particle_emitter_set_colour(emitter, 0, colour, colour, 0);
	}
	else
	{
		void *emitter = wheel_effect_info->sand_low_emitter;
		RGB_COLOUR colour;
		RGB_COLOUR start_colour;
		RGB_COLOUR end_colour;

		particle_emitter_enable(emitter);
		VECTOR_COPY(position, wheel->position);
		VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
		colour = get_smoke_colour(wheel->vertex_colour);
		colour = get_particle_effect_light_modified_colour(wheel->en, colour, 0.75f);
		start_colour = scale_rgb_colour(colour, 1.4f);
		end_colour = start_colour;
		if (wheel->index < 2)
		{
			if (wheel->index & 1)
				VECTOR_SCALE2(side, car_attitude->xv, wheel->speed * 0.1f);
			else
				VECTOR_SCALE2(side, car_attitude->xv, -wheel->speed * 0.1f);
			VECTOR_ADD(velocity, velocity, side);
		}
		particle_emitter_set_position(emitter, &position);
		particle_emitter_set_velocity(emitter, &velocity);
		particle_emitter_set_colour(emitter, 0, start_colour, end_colour, 0);
	}
}

// FUNCTION: 0x519a40
void emit_wheel_stream(WHEEL_EFFECT_WORK *wheel)
{
	WHEEL_EFFECT_DATA *wheel_effect_info = wheel->wheel_effect_info;
	VECTOR position;
	VECTOR side;
	void *emitter;
	VECTOR velocity;

	if (wheel->speed < 4.0f || wheel->spin < 20.0f)
		return;
	emitter = wheel_effect_info->stream_emitter;
	particle_emitter_enable(emitter);
	VECTOR_COPY(position, wheel->position);
	VECTOR_SCALE(velocity, wheel->direction, wheel->speed * 0.5f);
	if (wheel->index == 0 || wheel->index == 2)
	{
		VECTOR_SCALE(side, car_attitude->xv, 2.0f);
		VECTOR_NEGATE(velocity, side);
		VECTOR_ADD(velocity, velocity, car_attitude->yv);
		vector_xyz_normalise_function(&velocity, &velocity);
		VECTOR_SCALE(velocity, velocity, wheel->speed * (1.0f / 65.0f) * 3.0f);
	}
	else
	{
		VECTOR_SCALE(side, car_attitude->xv, 2.0f);
		VECTOR_ADD(velocity, side, car_attitude->yv);
		vector_xyz_normalise_function(&velocity, &velocity);
		VECTOR_SCALE(velocity, velocity, wheel->speed * (1.0f / 65.0f) * 3.0f);
	}
	particle_emitter_set_position(emitter, &position);
	particle_emitter_set_velocity(emitter, &velocity);
}

// FUNCTION: 0x519c20
void emit_wheel_leaves(WHEEL_EFFECT_WORK *wheel)
{
	VECTOR position;
	VECTOR velocity;

	if (wheel->speed < 4.0f || wheel->spin < 20.0f)
		return;
	VECTOR_COPY(position, wheel->position);
	VECTOR_SCALE(velocity, wheel->direction, wheel->speed * -0.8f);
	velocity.y += wheel->spin * 0.0085f;
	func_46d240(&position, &velocity);
}

// FUNCTION: 0x519cb0
int get_wheel_surface_type_colour(TERRAIN_CACHE *terrain_cache, RGB_COLOUR *texture_col, RGB_COLOUR *vertex_col)
{
	object_3d_id_number texture_id = get_3d_ground_last_elevation_system_texture(terrain_cache);
	TEXTURE *texture;
	int surface_type;

	if (!OBJECT_3D_ID_VALID(texture_id))
		return 0;
	*vertex_col = get_3d_ground_last_elevation_vertex_colour(terrain_cache);
	texture = get_object_3d_texture_ptr_from_id(texture_id);
	surface_type = data_8f20b0[(unsigned int)texture_id >> 16];
	if (texture)
		*texture_col = func_418040(texture);
	else
		*texture_col = sys_col_white;
	return surface_type;
}

// FUNCTION: 0x519d40
void set_tyremark_light(VECTOR *direction)
{
	VECTOR light;
	float dot;

	light.x = get_track_light_direction().z;
	light.y = 0.0f;
	light.z = -get_track_light_direction().x;
	light.w = 1.0f;
	vector_xyz_safe_normalise_function(&light, &light);
	dot = vector_xyz_dot_product_function(direction, &light);
	dot *= 0.5f;
	dot += 0.5f;
	set_skid_texture_v(dot);
}

// FUNCTION: 0x519db0
void start_new_wheel_effect(WHEEL_EFFECT_DATA *wheel_effect_info, VECTOR left, VECTOR right, int effect_id, RGB_COLOUR colour)
{
	TRACK_SECTOR *sector = get_track_sector_from_position(left.x, left.z);

	if (sector)
	{
		wheel_effect_info->skid = start_tyremark(effect_id, &left, colour, &sector->tyremark_list);
		wheel_effect_info->skid = add_to_tyremark(wheel_effect_info->skid, &left, &right, colour);
		wheel_effect_info->skid_delay = 0.0f;
		wheel_effect_info->status = effect_id;
	}
	else
	{
		wheel_effect_info->status = TYREMARK_TYPE_NONE;
		wheel_effect_info->skid_delay = 0.0f;
	}
}

// FUNCTION: 0x519e20
void stop_current_wheel_effect(WHEEL_EFFECT_DATA *wheel_effect_info, VECTOR left, VECTOR right)
{
	RGB_COLOUR colour;

	colour.a = 0;
	add_to_tyremark(wheel_effect_info->skid, &left, &right, colour);
	wheel_effect_info->skid = 0;
	wheel_effect_info->status = TYREMARK_TYPE_NONE;
	wheel_effect_info->skid_delay = 0.0f;
}

// FUNCTION: 0x519e70
void add_to_current_wheel_effect(WHEEL_EFFECT_DATA *wheel_effect_info, VECTOR left, VECTOR right, RGB_COLOUR colour)
{
	if (wheel_effect_info->skid_delay <= 0.0f)
	{
		wheel_effect_info->skid_delay = 1.0f / 15.0f;
		wheel_effect_info->skid = add_to_tyremark(wheel_effect_info->skid, &left, &right, colour);
		if (!wheel_effect_info->skid)
			start_new_wheel_effect(wheel_effect_info, left, right, wheel_effect_info->status, colour);
	}
	else
	{
		move_tyremark(wheel_effect_info->skid, &left, &right);
		wheel_effect_info->skid_delay -= game_delta_time;
	}
}

// FUNCTION: 0x519f00
RGB_COLOUR get_tyremark_colour(int effect_id, RGB_COLOUR surface_colour)
{
	RGB_COLOUR colour;

	switch (effect_id)
	{
		case TYREMARK_TYPE_DENT:
			colour = surface_colour;
			colour.r /= 2;
			colour.g /= 2;
			colour.b /= 2;
			colour.r += 128;
			colour.g += 128;
			colour.b += 128;
			colour.a = 0;
			break;
		case TYREMARK_TYPE_SKID:
			colour.r = 0;
			colour.g = 0;
			colour.b = 0;
			colour.a = 0;
			break;
		default:
			colour.r = 255;
			colour.g = 255;
			colour.b = 255;
			colour.a = 0;
			break;
	}
	return colour;
}

// FUNCTION: 0x519fb0
RGB_COLOUR get_smoke_colour(RGB_COLOUR surface_colour)
{
	RGB_COLOUR col;
	float blue;
	float green;
	float red;
	float factor;

	factor = PARTICLE_RANDOM * 0.4f + 0.8f;
	col = surface_colour;
	red = CLAMP(col.r * factor, 0.0f, 255.0f);
	col.r = (unsigned char)red;
	green = CLAMP(col.g * factor, 0.0f, 255.0f);
	col.g = (unsigned char)green;
	blue = CLAMP(col.b * factor, 0.0f, 255.0f);
	col.b = (unsigned char)blue;
	return col;
}

// FUNCTION: 0x51a140
int get_mud_height(CAR_MODEL_STATE *car)
{
	float height = car->model->wheels[2].contact->height;
	float *object = get_object_3d_collision_bounds(((CAR_EFFECT_ENTITY *)car->model->en->data)->object_id);

	if (height - object[4] > 0.9f)
		return 3;
	return 1;
}

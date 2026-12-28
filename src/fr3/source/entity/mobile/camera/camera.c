/* What the cameras' updates and the renderer ask of a camera: its group, viewport and focus position, and the drawing of the
   director's cameras. Names from FR2 where it has the function, ours otherwise. */

#include <math.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <app3d.h>
#include <debug.h>
#include <director.h>
#include <frametime.h>
#include <gd_funcs.h>
#include <matrix.h>
#include <misc3d.h>
#include <obj3d.h>
#include <trackdb.h>
#include <vector.h>

#define PI 3.14159265358979323846
#define RAD(angle) ((angle) * 0.0174532924f)
#define DEG(angle) ((angle) * 57.29578f)
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define VECTOR_CLEAR(v) (v).x = 0.0f; (v).y = 0.0f; (v).z = 0.0f; (v).w = 0.0f
#define VECTOR_ADD(v, a) (v).x += (a).x; (v).y += (a).y; (v).z += (a).z; (v).w += (a).w
#define VECTOR_SCALE(v, s) (v).x *= (s); (v).y *= (s); (v).z *= (s); (v).w *= (s)
#define VECTOR_SUBTRACT(v, a, b) (v).x = (a).x - (b).x; (v).y = (a).y - (b).y; (v).z = (a).z - (b).z; (v).w = (a).w - (b).w

#define DIRECTOR(camera) fn_get_entity_parent[(camera)->type][LIST_TYPE_DIRECTOR_CAMERA]((camera), LIST_TYPE_DIRECTOR_CAMERA)
#define CHILD(en, list) fn_get_entity_first_child[(en)->type][list]((en), list)
#define SUBJECT(director) CHILD(director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT)

/* CAMERA_ENTITY's data_ec and MOUNTING_ENTITY's data_c0: what is left of the last subject's position while a new one takes over */
typedef struct
{
	float scale;
	VECTOR offset;
} CAMERA_BLEND;

/* CAMERA_ENTITY's data_b4: a camera turned by hand; only the flags. */
typedef struct
{
	float field_of_view;
	unsigned char data_4_0 : 1;
	unsigned char data_4_1 : 1;
	unsigned char turned : 1;
} CAMERA_FREE_LOOK_FLAGS;

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x48];
	float length;
} TRACK_LENGTH_DATA;

char *camera_subject_type_names[] =
{
	"CAMERA_SUBJECT_TYPE_INVALID",
	"CAMERA_SUBJECT_TYPE_FIRST",
	"CAMERA_SUBJECT_TYPE_LAST",
	"CAMERA_SUBJECT_TYPE_PLAYER"
};

char *camera_level_type_names[] =
{
	"CAMERA_LEVEL_TYPE_INVALID",
	"CAMERA_LEVEL_TYPE_PRIMARY",
	"CAMERA_LEVEL_TYPE_SECONDARY"
};

extern float game_delta_time;
extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;
extern char *get_3d_scene_camera_name(struct CAMERA_DATA_STRUCT *camera_data, object_3d_id_number id);
extern VECTOR get_director_subject_position(ENTITY *subject);
extern VECTOR get_mounting_offset(ENTITY *mounting_en);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_on_centre_line_from_param(float interpolant, int vertex, VECTOR *position);
extern int get_show_hud_flag(void);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);

CAMERA_VIEWPORT get_camera_viewport(ENTITY *camera_en);
VECTOR get_camera_focus_position(ENTITY *camera_en);
VECTOR get_camera_subject_offset(ENTITY *camera_en);
ENTITY *get_default_director_camera(ENTITY *camera_en);
VECTOR get_camera_interpolant_focus_position(ENTITY *camera_en);
VECTOR get_camera_blend_focus_position(ENTITY *camera_en);
VECTOR get_camera_subjects_focus_position(ENTITY *camera_en);
VECTOR get_camera_look_ahead_offset(ENTITY *camera_en);
void get_camera_subjects_edges(ENTITY *camera_en, VECTOR *left, VECTOR *right);
void set_camera_render_target_view_angle(ENTITY *camera_en);

// FUNCTION: 0x4d4d10
int get_camera_entity_group(ENTITY *en)
{
	CAMERA_ENTITY *raw = en->data;
	int group = raw->group;
	struct CAMERA_DATA_STRUCT *camera_data = raw->camera_data;

	if (camera_data)
	{
		char *name;
		object_3d_id_number id = get_track_objects_id();

		if (!OBJECT_3D_ID_VALID(id))
		{
		}
		name = get_3d_scene_camera_name(camera_data, id);
		if (!name)
			name = get_3d_scene_camera_name(camera_data, get_misc_3d_generic_car_id());
		if (name)
		{
			if (strcmp(name, "STARTA") && strcmp(name, "STARTB") && strcmp(name, "STARTC") && !strcmp(name, "FINISH_LINE"))
				group = 5;
		}
	}
	return group;
}

// FUNCTION: 0x4d4dc0
int compare_camera_entity_name(ENTITY *camera_en, char *name)
{
	CAMERA_ENTITY *raw;
	int result = 0;

	raw = camera_en->data;
	switch (raw->group)
	{
		case 1:
		case 2:
		case 3:
			if (!strcmp(name, ((CAMERA_ENTITY *)camera_en->data)->name))
				result = 1;
			break;
		case 14:
		{
			object_3d_id_number id = get_misc_3d_generic_car_id();

			if (!OBJECT_3D_ID_VALID(id))
			{
			}
			if (!strcmp(name, get_3d_scene_camera_name(((CAMERA_ENTITY *)camera_en->data)->camera_data, id)))
				result = 1;
			break;
		}
	}
	return result;
}

/* A camera's part of the director's viewport. */
// FUNCTION: 0x4d4e70
CAMERA_VIEWPORT get_camera_viewport(ENTITY *camera_en)
{
	CAMERA_VIEWPORT viewport;
	CAMERA_ENTITY *raw = camera_en->data;
	ENTITY *director_en = DIRECTOR(camera_en);
	DIRECTOR_VIEWPORT *director_viewport = get_director_viewport(director_en);

	viewport.width = (raw->viewport.x2 - raw->viewport.x1) * director_viewport->width;
	viewport.height = (raw->viewport.y2 - raw->viewport.y1) * director_viewport->height;
	viewport.x1 = raw->viewport.x1 * (director_viewport->x2 - director_viewport->x1) + director_viewport->x1;
	viewport.y1 = raw->viewport.y1 * (director_viewport->y2 - director_viewport->y1) + director_viewport->y1;
	viewport.x2 = raw->viewport.x2 * (director_viewport->x2 - director_viewport->x1) + director_viewport->x1;
	viewport.y2 = raw->viewport.y2 * (director_viewport->y2 - director_viewport->y1) + director_viewport->y1;
	return viewport;
}

// FUNCTION: 0x4d4f40
void set_camera_viewport(ENTITY *camera_en, CAMERA_VIEWPORT *viewport)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	CAMERA_ENTITY *raw = camera_en->data;
	DIRECTOR_VIEWPORT *director_viewport = get_director_viewport(director_en);

	viewport->width = (viewport->x2 - viewport->x1) * director_viewport->width;
	viewport->height = (viewport->y2 - viewport->y1) * director_viewport->height;
	raw->viewport = *viewport;
}

// FUNCTION: 0x4d4fa0
int get_subject_body_visible_with_camera(ENTITY *camera_en, ENTITY *en)
{
	ENTITY *director_en = DIRECTOR(camera_en);

	if (SUBJECT(director_en) == en)
		return ((CAMERA_ENTITY *)camera_en->data)->subject_visible;
	return 1;
}

/* Is this the active camera, following this entity? */
// FUNCTION: 0x4d5000
int get_camera_follows_subject(ENTITY *camera_en, ENTITY *en)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	int result = 0;

	if (CHILD(director_en, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE) == camera_en && SUBJECT(director_en) == en)
		result = 1;
	return result;
}

// FUNCTION: 0x4d50a0
void calculate_camera_attitude(ENTITY *camera_en, VECTOR *focus, VIEWPOINT *viewpoint)
{
	VIEWPOINT subject_viewpoint;
	int sub_type = ((CAMERA_ENTITY *)camera_en->data)->sub_type;
	ENTITY *director_en = DIRECTOR(camera_en);
	ENTITY *subject_en = SUBJECT(director_en);

	switch (sub_type)
	{
		case 3:
		{
			copy_matrix(&subject_viewpoint, &((CAR_ENTITY *)subject_en->data)->viewpoint);
			copy_matrix(viewpoint, &subject_viewpoint);
			break;
		}
		case 9:
		case 12:
		{
			copy_matrix(&subject_viewpoint, &((CAR_ENTITY *)subject_en->data)->viewpoint);
			viewpoint->zv.x = -subject_viewpoint.zv.x;
			viewpoint->zv.y = -subject_viewpoint.zv.y;
			viewpoint->zv.z = -subject_viewpoint.zv.z;
			viewpoint->zv.w = -subject_viewpoint.zv.w;
			viewpoint->xv.x = -subject_viewpoint.xv.x;
			viewpoint->xv.y = -subject_viewpoint.xv.y;
			viewpoint->xv.z = -subject_viewpoint.xv.z;
			viewpoint->xv.w = -subject_viewpoint.xv.w;
			vector_xyz_cross_product_function(&viewpoint->yv, &subject_viewpoint.xv, &subject_viewpoint.zv);
			break;
		}
		default:
		{
			VECTOR direction;
			VECTOR position = ((CAMERA_ENTITY *)camera_en->data)->viewpoint.position;

			VECTOR_SUBTRACT(direction, *focus, position);
			vector_xyz_safe_normalise_function(&direction, &direction);
			get_3d_matrix_from_unit_vector(viewpoint, &direction);
			break;
		}
	}
}

/* Where a camera looks. */
// FUNCTION: 0x4d5220
VECTOR get_camera_focus_position(ENTITY *camera_en)
{
	ENTITY *subject_en;
	VECTOR offset;
	VECTOR position;

	switch (((CAMERA_ENTITY *)camera_en->data)->sub_type)
	{
		case 2:
		case 6:
		case 14:
			position = get_camera_subjects_focus_position(camera_en);
			break;
		case 8:
			position = get_camera_interpolant_focus_position(camera_en);
			break;
		case 11:
			position = get_camera_blend_focus_position(camera_en);
			break;
		default:
		{
			ENTITY *director_en = DIRECTOR(camera_en);

			VECTOR_CLEAR(position);
			subject_en = SUBJECT(director_en);
			if (subject_en)
			{
				position = get_director_subject_position(subject_en);
				offset = get_camera_subject_offset(camera_en);
				VECTOR_ADD(position, offset);
			}
			break;
		}
	}
	return position;
}

/* The camera's offset from its subject, turned to the subject's attitude. */
// FUNCTION: 0x4d5320
VECTOR get_camera_subject_offset(ENTITY *camera_en)
{
	VIEWPOINT viewpoint;
	VECTOR offset;
	ENTITY *director_en;
	ENTITY *subject_en;

	VECTOR_CLEAR(offset);
	director_en = DIRECTOR(camera_en);
	subject_en = SUBJECT(director_en);
	if (subject_en)
	{
			copy_matrix(&viewpoint, &((CAR_ENTITY *)subject_en->data)->viewpoint);
		offset = ((CAMERA_ENTITY *)camera_en->data)->offset;
		multiply_3d_matrix_vector(&offset, &viewpoint, &offset);
	}
	return offset;
}

/* The focus position on its way to the race camera's. */
// FUNCTION: 0x4d53d0
VECTOR get_camera_position_towards_next_camera(ENTITY *camera_en)
{
	float delta_time;
	float *scale = ((CAMERA_ENTITY *)camera_en->data)->transition;
	ENTITY *next_camera_en = get_default_director_camera(camera_en);
	VECTOR position = ((CAMERA_ENTITY *)camera_en->data)->focus;
	VECTOR movement;
	float ratio;
	float time_length;
	VECTOR target;
	float time;

	delta_time = game_delta_time;
	update_camera(next_camera_en, delta_time);
	target = ((CAMERA_ENTITY *)next_camera_en->data)->focus;
	time = ((CAMERA_ENTITY *)camera_en->data)->current_time;
	time_length = ((CAMERA_ENTITY *)camera_en->data)->time_length;
	ratio = time / time_length;
	ratio *= *scale;
	VECTOR_SUBTRACT(movement, target, position);
	if (time <= time_length)
	{
		VECTOR_SCALE(movement, ratio);
		VECTOR_ADD(position, movement);
	}
	return position;
}

// FUNCTION: 0x4d5500
ENTITY *get_default_director_camera(ENTITY *camera_en)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	int camera_group = get_director_default_camera_group(director_en);
	int groups;

	switch (camera_group)
	{
		case 1:
		case 3:
			groups = 3;
			break;
		default:
			groups = 0;
#line 693 "\fr3\source\entity\mobile\camera\camera.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("MOUNTING: Invalid GAMEDATA_DEFAULT_CAMERA_TYPE %d", camera_group);
			break;
		case 2:
			groups = 2;
			break;
	}
	return get_next_director_camera_in_groups(director_en, 0, &groups, 1);
}

/* The focus position of a camera beside the track: the offset's z is a distance along it. */
// FUNCTION: 0x4d55a0
VECTOR get_camera_interpolant_focus_position(ENTITY *camera_en)
{
	ENTITY *mounting_en = CHILD(camera_en, LIST_TYPE_CAMERA_MOUNTING);
	MOUNTING_ENTITY *mounting = mounting_en->data;
	float interpolant = ((MOUNTING_ENTITY *)mounting_en->data)->interpolant;
	float length = do_not_use_externd_ai_track->length;
	VECTOR offset = ((CAMERA_ENTITY *)camera_en->data)->offset;
	float distance = offset.z;
	int vertex;
	VECTOR subject_offset;
	VECTOR position;

	interpolant = interpolant + offset.z / length;
	if (interpolant > 1.0f)
		interpolant -= 1.0f;
	else if (interpolant < 0.0f)
		interpolant += 1.0f;
	vertex = calc_current_vertex(interpolant, 0);
	VECTOR_CLEAR(position);
	get_position_on_centre_line_from_param(interpolant, vertex, &position);
	offset.z = 0.0f;
	((CAMERA_ENTITY *)camera_en->data)->offset = offset;
	subject_offset = get_camera_subject_offset(camera_en);
	VECTOR_ADD(position, subject_offset);
	offset.z = distance;
	((CAMERA_ENTITY *)camera_en->data)->offset = offset;
	return position;
}

// FUNCTION: 0x4d56e0
VECTOR get_camera_blend_focus_position(ENTITY *camera_en)
{
	VECTOR offset;
	VECTOR movement;
	VECTOR position;
	CAMERA_BLEND *blend = (CAMERA_BLEND *)((CAMERA_ENTITY *)camera_en->data)->blend;
	ENTITY *director_en = DIRECTOR(camera_en);
	ENTITY *last_camera_en = CHILD(director_en, LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
	ENTITY *subject_en = SUBJECT(director_en);

	position = get_director_subject_position(subject_en);
	offset = get_camera_subject_offset(last_camera_en);
	VECTOR_ADD(position, offset);
	movement.x = blend->offset.x * blend->scale;
	movement.y = blend->offset.y * blend->scale;
	movement.z = blend->offset.z * blend->scale;
	movement.w = blend->offset.w * blend->scale;
	VECTOR_ADD(position, movement);
	return position;
}

/* Starts a camera's move from the last subject to the new one. */
// FUNCTION: 0x4d5810
void initialise_camera_blend(ENTITY *camera_en)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	ENTITY *last_camera_en = CHILD(director_en, LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
	ENTITY *last_mounting_en = CHILD(last_camera_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *subject_en = SUBJECT(director_en);
	ENTITY *last_subject_en = CHILD(director_en, LIST_TYPE_DIRECTOR_SUBJECT_HISTORY);
	ENTITY *mounting_en;
	VECTOR offset;
	VECTOR new_position;
	VECTOR focus;
	VECTOR new_focus;
	VECTOR position;
	float field_of_view;
	CAMERA_BLEND *camera_blend;
	CAMERA_BLEND *mounting_blend;

	set_director_subject(director_en, last_subject_en);
	focus = get_camera_focus_position(last_camera_en);
	position = get_director_subject_position(last_subject_en);
	offset = get_mounting_offset(last_mounting_en);
	VECTOR_ADD(position, offset);
	set_director_subject(director_en, subject_en);
	field_of_view = ((CAMERA_ENTITY *)last_camera_en->data)->field_of_view;
	mounting_en = CHILD(camera_en, LIST_TYPE_CAMERA_MOUNTING);
	camera_blend = (CAMERA_BLEND *)((CAMERA_ENTITY *)camera_en->data)->blend;
	mounting_blend = (CAMERA_BLEND *)((MOUNTING_ENTITY *)mounting_en->data)->blend;
	new_focus = get_camera_focus_position(last_camera_en);
	new_position = get_director_subject_position(subject_en);
	offset = get_mounting_offset(last_mounting_en);
	VECTOR_ADD(new_position, offset);
	((CAMERA_ENTITY *)camera_en->data)->viewpoint.position = position;
	((CAMERA_ENTITY *)camera_en->data)->focus = focus;
	((CAMERA_ENTITY *)camera_en->data)->field_of_view = field_of_view;
	((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position = position;
	VECTOR_SUBTRACT(mounting_blend->offset, position, new_position);
	VECTOR_SUBTRACT(camera_blend->offset, focus, new_focus);
}

/* The middle between the director's first and last subject. */
// FUNCTION: 0x4d5a50
VECTOR get_camera_subjects_focus_position(ENTITY *camera_en)
{
	VECTOR first;
	VECTOR difference;
	VECTOR position;
	VECTOR last;
	ENTITY *director_en;
	ENTITY *subject_en;

	VECTOR_CLEAR(position);
	director_en = DIRECTOR(camera_en);
	subject_en = SUBJECT(director_en);
	if (subject_en)
	{
		VECTOR offset;

		first = get_director_subject_position(subject_en);
		last = get_director_subject_position(get_entity_last_child(director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT));
		VECTOR_SUBTRACT(difference, last, first);
		position.x = first.x + difference.x * 0.5f;
		position.y = first.y + difference.y * 0.5f;
		position.z = first.z + difference.z * 0.5f;
		position.w = first.w + difference.w * 0.5f;
		offset = get_camera_look_ahead_offset(camera_en);
		VECTOR_ADD(position, offset);
	}
	position.y += 0.5f;
	return position;
}

/* How far ahead of its subject a camera looks, by its speed. */
// FUNCTION: 0x4d5b90
VECTOR get_camera_look_ahead_offset(ENTITY *camera_en)
{
	ENTITY *subject_en;
	ENTITY *director_en;
	VECTOR offset;

	VECTOR_CLEAR(offset);
	director_en = DIRECTOR(camera_en);
	subject_en = SUBJECT(director_en);
	if (subject_en)
	{
		float speed;
		VIEWPOINT viewpoint;
		float distance;
		CAR_ENTITY *car;
		float maximum;
		float ratio;

		copy_matrix(&viewpoint, &((CAR_ENTITY *)subject_en->data)->viewpoint);
		offset.x = viewpoint.zv.x;
		offset.y = viewpoint.zv.y;
		offset.z = viewpoint.zv.z;
		offset.w = viewpoint.zv.w;
		vector_xyz_safe_normalise_function(&offset, &offset);
		distance = ((DIRECTOR_ENTITY *)director_en->data)->look_ahead_distance;
		car = subject_en->data;
		speed = car->speed;
		maximum = car->max_speed;
		ratio = speed / maximum;
		distance *= ratio;
		VECTOR_SCALE(offset, distance);
	}
	return offset;
}

/* The angle that takes in the first and the last subject. */
// FUNCTION: 0x4d5ca0
float get_camera_subjects_view_angle(ENTITY *camera_en)
{
	VECTOR position;
	VECTOR left_direction;
	VECTOR right;
	VECTOR left;
	VECTOR right_direction;
	float cosine;

	get_camera_subjects_edges(camera_en, &left, &right);
	position = ((CAMERA_ENTITY *)camera_en->data)->viewpoint.position;
	VECTOR_SUBTRACT(left_direction, position, left);
	VECTOR_SUBTRACT(right_direction, position, right);
	vector_xyz_safe_normalise_function(&left_direction, &left_direction);
	vector_xyz_safe_normalise_function(&right_direction, &right_direction);
	cosine = vector_xyz_dot_product_function(&left_direction, &right_direction);
	cosine = CLAMP(cosine, -1.0f, 1.0f);
	return DEG((float)acos(cosine));
}

// FUNCTION: 0x4d5da0
void get_camera_subjects_edges(ENTITY *camera_en, VECTOR *left, VECTOR *right)
{
	VECTOR last;
	ENTITY *director_en;
	ENTITY *subject_en;

	VECTOR_CLEAR(*left);
	VECTOR_CLEAR(*right);
	director_en = DIRECTOR(camera_en);
	subject_en = SUBJECT(director_en);
	if (subject_en)
	{
		ENTITY *last_subject_en = get_entity_last_child(director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
		VECTOR side = ((CAMERA_ENTITY *)camera_en->data)->viewpoint.xv;
		VECTOR margin;
		VECTOR first;

		margin.x = side.x * 2.2f;
		margin.y = side.y * 2.2f;
		margin.z = side.z * 2.2f;
		margin.w = side.w * 2.2f;
		first = get_director_subject_position(subject_en);
		last = get_director_subject_position(last_subject_en);
		VECTOR_SUBTRACT(*left, first, margin);
		right->x = last.x + margin.x;
		right->y = last.y + margin.y;
		right->z = last.z + margin.z;
		right->w = last.w + margin.w;
	}
}

// FUNCTION: 0x4d5ee0
void set_camera_render_target(ENTITY *camera_en)
{
	int active;
	ENTITY *director_en = DIRECTOR(camera_en);
	CAMERA_ENTITY *raw = camera_en->data;
	int player_index = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
	CAMERA_VIEWPORT viewport;

	set_application_render_target_camera_entity(player_index, 0, camera_en);
	set_application_render_target_viewpoint(player_index, 0, &raw->viewpoint);
	set_camera_render_target_view_angle(camera_en);
	viewport = get_camera_viewport(camera_en);
	set_application_render_target_draw_area(player_index, 0, viewport.x1, viewport.y1, viewport.x2, viewport.y2);
	get_director_viewport(director_en);
	active = ((DIRECTOR_ENTITY *)director_en->data)->active;
	set_application_render_target_aspect(player_index, 0, viewport.width, viewport.height);
	set_application_render_target_drawable(player_index, 0, active);
	set_application_render_target_drawable(player_index, 1, 0);
}

// FUNCTION: 0x4d5fa0
void hide_secondary_camera(ENTITY *camera_en)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	ENTITY *driver_en = fn_get_entity_parent[director_en->type][LIST_TYPE_DIRECTOR](director_en, LIST_TYPE_DIRECTOR);
	int player_index = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
	DIRECTOR_VIEWPORT *viewport = get_director_viewport(director_en);
	int mirror_enabled = get_driver_profile_mirror_enabled();
	int ready = get_show_hud_flag();

	set_application_render_target_drawable(player_index, 1, 0);
}

// FUNCTION: 0x4d6020
void set_camera_viewpoint_render_targets(ENTITY *camera_en)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	int player_index = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
	int locked;
	CAMERA_FREE_LOOK_FLAGS *free_look;
	CAMERA_ENTITY *raw;

	raw = camera_en->data;
	set_camera_render_target(camera_en);
	set_application_render_target_subject_viewpoint(player_index, 0, &raw->viewpoint);
	raw = camera_en->data;
	free_look = raw->free_look;
	locked = 0;
	if (free_look)
		locked = !free_look->turned;
	if (locked == 1)
	{
		ENTITY *child_en = fn_get_entity_child_succ[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](camera_en,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

		while (child_en)
		{
			hide_secondary_camera(child_en);
			child_en = fn_get_entity_child_succ[child_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](child_en,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
		}
	}
}

// FUNCTION: 0x4d60e0
void set_camera_subject_render_targets(ENTITY *camera_en)
{
	int group;
	int player_index;
	ENTITY *child_en;
	ENTITY *director_en;
	ENTITY *subject_en;

	set_camera_render_target(camera_en);
	director_en = DIRECTOR(camera_en);
	player_index = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
	subject_en = SUBJECT(director_en);
	if (subject_en)
		set_application_render_target_subject_viewpoint(player_index, 0, &((CAR_ENTITY *)subject_en->data)->viewpoint);
	group = ((CAMERA_ENTITY *)camera_en->data)->group;
	if (group == 15 || group == 14)

		set_application_render_target_drawable(player_index, 1, 0);
	else
	{
		child_en = fn_get_entity_child_succ[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](camera_en,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

		while (child_en)
		{
			hide_secondary_camera(child_en);
			child_en = fn_get_entity_child_succ[child_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](child_en,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
		}
	}
}

// FUNCTION: 0x4d61c0
void set_camera_render_target_view_angle(ENTITY *camera_en)
{
	ENTITY *director_en = DIRECTOR(camera_en);
	int player_index = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
	CAMERA_ENTITY *raw = camera_en->data;
	float field_of_view = raw->field_of_view;

	switch (raw->level)
	{
		case 1:
			field_of_view = RAD(field_of_view);
			set_application_render_target_view_angle(player_index, 0, field_of_view, 0);
			break;
		case 2:
			field_of_view = RAD(field_of_view);
			set_application_render_target_view_angle(player_index, 1, field_of_view, 0);
			break;
	}
}

// FUNCTION: 0x4d6250
int get_camera_covers_sub_objects(ENTITY *camera_en, int *sub_objects, int number_of_sub_objects)
{
	int loop;
	int result = 0;
	int sub_object = (int)((CAMERA_ENTITY *)camera_en->data)->camera_data;

	if (sub_object)
	{
		for (loop = 0; loop < number_of_sub_objects; loop++)
		{
			if (sub_object == sub_objects[loop])
				result = 1;
		}
	}
	return result;
}

// FUNCTION: 0x4d6290
void set_camera_shake_speed(ENTITY *camera_en, float time)
{
	CAMERA_SHAKE *shake = ((CAMERA_ENTITY *)camera_en->data)->shake;

	if (shake)
		shake->speed = time;
}

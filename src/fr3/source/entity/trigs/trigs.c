/* \fr3\source\entity\trigs\trigs.c: the triggers along a track (gates, start/finish line, target points), kept in the
   track's trigs list sorted by interpolant; each car has the next one it must pass. destroy_trigger_entities,
   attach_first_trigger_to_cars, sort_and_insert_trigger_into_trigger_list and check_next_trigger are FR2's names, the
   others are ours. */

#include <string.h>
#include <debug.h>
#include <vector.h>
#include <entity.h>
#include <ent_data.h>

enum
{
	TRIGS_TYPE_INVALID,
	TRIGS_TYPE_GATE_LEAD,
	TRIGS_TYPE_GATE_MAIN,
	TRIGS_TYPE_RELAY_PARTNER_START,
	TRIGS_TYPE_START_FINISH_LINE,
	TRIGS_TYPE_TARGET_POINT
};

extern ENTITY *get_track_entity(void);
extern ENTITY *get_session_entity(void);
extern ENTITY *create_script_positioned_obstacle(char *name, char *group, float interpolant, float offset, int x);
extern int calc_current_vertex(float interpolant, int a);
extern void get_position_with_offset_on_centre_line(float interpolant, int index, float offset, VECTOR *position);
extern double vector_xyz_sqr_range(VECTOR *a, VECTOR *b);
extern void bubble_sort(void *data, int count, int size, int (*compare)(ENTITY **a, ENTITY **b));
extern int compare_trigger_values(ENTITY **a, ENTITY **b);
extern void insert_trigs_entity_into_update_list(ENTITY *en);

void sort_and_insert_trigger_into_trigger_list(ENTITY *en);
int check_trigger_reached(ENTITY *car, float interpolant);

char *trigs_type_names[] =
{
	"TRIGS_TYPE_INVALID",
	"GATE_LEAD",
	"GATE_MAIN",
	"RELAY_PARTNER_START",
	"START_FINISH_LINE",
	"TARGET_POINT"
};

// FUNCTION: 0x4ef530
ENTITY *create_trigs_entity(int type, float interpolant, float offset, float radius, int update)
{
	ENTITY *track_en = get_track_entity();
	ENTITY *en = create_entity(ENTITY_TYPE_TRIGS, ENTITY_ATTR_PARENT, LIST_TYPE_TRIGS, track_en, ENTITY_ATTR_END);
	TRIGS_ENTITY *raw = en->data;

	raw->offset = offset;
	((TRIGS_ENTITY *)en->data)->radius = radius;
	((TRIGS_ENTITY *)en->data)->radius_squared = radius * radius;
	((TRIGS_ENTITY *)en->data)->trigs_type = type;
	((TRIGS_ENTITY *)en->data)->interpolant = interpolant;
	raw->position.x = 0.0f;
	raw->position.y = 0.0f;
	raw->position.z = 0.0f;
	raw->position.w = 0.0f;
	switch (type)
	{
		case TRIGS_TYPE_GATE_LEAD:
			((TRIGS_ENTITY *)en->data)->left_cone = create_script_positioned_obstacle("LEADERCONE", "CONE", interpolant, offset - radius, update);
			((TRIGS_ENTITY *)en->data)->right_cone = create_script_positioned_obstacle("LEADERCONE", "CONE", interpolant, offset + radius, update);
			break;
		case TRIGS_TYPE_GATE_MAIN:
			((TRIGS_ENTITY *)en->data)->left_cone = create_script_positioned_obstacle("MARKER_CONE", "CONE", interpolant, offset - radius, update);
			((TRIGS_ENTITY *)en->data)->right_cone = create_script_positioned_obstacle("MARKER_CONE", "CONE", interpolant, offset + radius, update);
			break;
		case TRIGS_TYPE_RELAY_PARTNER_START:
			break;
		case TRIGS_TYPE_START_FINISH_LINE:
			{
				int index = calc_current_vertex(interpolant, 0);

				get_position_with_offset_on_centre_line(interpolant, index, offset, &raw->position);
			}
			break;
		case TRIGS_TYPE_TARGET_POINT:
			{
				int index = calc_current_vertex(interpolant, 0);

				get_position_with_offset_on_centre_line(interpolant, index, offset, &raw->position);
			}
			break;
		default:
#line 143 "\fr3\source\entity\trigs\trigs.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown trigs type");
			break;
	}
	sort_and_insert_trigger_into_trigger_list(en);
	if (update)
		insert_trigs_entity_into_update_list(en);
	return en;
}

// FUNCTION: 0x4ef6b0
void destroy_trigger_entities(void)
{
	ENTITY *track_en = get_track_entity();
	ENTITY *trigger_en;


	trigger_en = fn_get_entity_first_child[track_en->type][LIST_TYPE_TRIGS](track_en, LIST_TYPE_TRIGS);
	while (trigger_en)
	{
		ENTITY *destroy_trigger = trigger_en;

		destroy_entity(destroy_trigger);
		trigger_en = fn_get_entity_first_child[track_en->type][LIST_TYPE_TRIGS](track_en, LIST_TYPE_TRIGS);
	}
}

// FUNCTION: 0x4ef700
void sort_and_insert_trigger_into_trigger_list(ENTITY *en)
{
	ENTITY *track_en = get_track_entity();
	ENTITY *trigger_head = fn_get_entity_first_child[track_en->type][LIST_TYPE_TRIGS](track_en, LIST_TYPE_TRIGS);

	if (!trigger_head)
		insert_entity_into_parents_child_list(en, LIST_TYPE_TRIGS, track_en, NULL);
	else
	{
		float interpolant = ((TRIGS_ENTITY *)en->data)->interpolant;
		float next_interpolant = ((TRIGS_ENTITY *)trigger_head->data)->interpolant;

		if (interpolant <= next_interpolant)
			insert_entity_into_parents_child_list(en, LIST_TYPE_TRIGS, track_en, NULL);
		else
		{
			while (1)
			{
				ENTITY *trigger_next = fn_get_entity_child_succ[trigger_head->type][LIST_TYPE_TRIGS](trigger_head, LIST_TYPE_TRIGS);

				if (!trigger_next)
					break;
				next_interpolant = ((TRIGS_ENTITY *)trigger_next->data)->interpolant;
				if (interpolant <= next_interpolant)
					break;
				trigger_head = trigger_next;
			}
			insert_entity_into_parents_child_list(en, LIST_TYPE_TRIGS, track_en, trigger_head);
		}
	}
}

// FUNCTION: 0x4ef7b0
void attach_first_trigger_to_cars(void)
{
	ENTITY *track_en = get_track_entity();
	ENTITY *trigger_en = fn_get_entity_first_child[track_en->type][LIST_TYPE_TRIGS](track_en, LIST_TYPE_TRIGS);
	ENTITY *session_en = get_session_entity();
	ENTITY *car_en;

	for (car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
		car_en && trigger_en; car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR))
		((CAR_ENTITY *)car_en->data)->next_trigger = trigger_en;
}

// FUNCTION: 0x4ef840
void check_next_trigger(ENTITY *car_en, int force)
{
	CAR_ENTITY *car_raw = car_en->data;
	ENTITY *trigger_en = car_raw->next_trigger;
	float time;
	int type;
	float interpolant;

	if (!trigger_en)
		return;
	interpolant = ((TRIGS_ENTITY *)trigger_en->data)->interpolant;
	type = ((TRIGS_ENTITY *)trigger_en->data)->trigs_type;
	if (type == TRIGS_TYPE_TARGET_POINT)
	{
		float radius_squared;
		float distance;
		VECTOR *position = &car_raw->viewpoint.position;

		distance = (float)vector_xyz_sqr_range(position, &((TRIGS_ENTITY *)trigger_en->data)->position);
		radius_squared = ((TRIGS_ENTITY *)trigger_en->data)->radius_squared;
		if (force || distance < radius_squared)
		{
			ENTITY *session_en;
			ENTITY *next;

			notify_entity(0xd, get_gameplay_entity(), car_en, trigger_en);
			session_en = get_session_entity();
			car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);
			next = get_entity_child_succ_circular(trigger_en, LIST_TYPE_TRIGS);
			for (; car_en; car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR))
				((CAR_ENTITY *)car_en->data)->next_trigger = next;
		}
		return;
	}
	if (!(force || check_trigger_reached(car_en, interpolant)))
		return;
	time = ((CAR_ENTITY *)car_en->data)->total_interpolant;
	switch (type)
	{
		case TRIGS_TYPE_GATE_LEAD:
		case TRIGS_TYPE_TARGET_POINT:
			break;
		case TRIGS_TYPE_START_FINISH_LINE:
			if (force || !(car_raw->last_trigger_interpolant + 0.1f >= time))
			{
				car_raw->last_trigger_interpolant = time;
				notify_entity(8, get_gameplay_entity(), car_en);
			}
			break;
		case TRIGS_TYPE_GATE_MAIN:
		case TRIGS_TYPE_RELAY_PARTNER_START:
			notify_entity(0xd, get_gameplay_entity(), car_en, trigger_en);
			break;
		default:
#line 490 "\fr3\source\entity\trigs\trigs.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown trigs type");
			break;
	}
	car_raw->next_trigger = get_entity_child_succ_circular(trigger_en, LIST_TYPE_TRIGS);
}

// FUNCTION: 0x4ef9e0
int check_trigger_reached(ENTITY *car, float interpolant)
{
	CAR_ENTITY *raw = car->data;
	int reached = 0;
	float total = raw->total_interpolant;
	float previous_total = raw->previous_total_interpolant;
	float current = raw->interpolant;
	float previous = raw->previous_interpolant;

	if (total != previous_total && total > previous_total)
	{
		if (previous > current)
			reached = interpolant > previous || interpolant <= current;
		else
			reached = interpolant > previous && interpolant <= current;
	}
	return reached;
}

// FUNCTION: 0x4efa70
void sort_trigger_list(void)
{
	ENTITY *triggers[200];
	ENTITY *track_en;
	ENTITY *trigger_en;
	ENTITY *previous;
	int number;
	int i;

	memset(triggers, 0, sizeof(triggers));
	track_en = get_track_entity();
	number = 0;
	trigger_en = fn_get_entity_first_child[track_en->type][LIST_TYPE_TRIGS](track_en, LIST_TYPE_TRIGS);
	while (trigger_en)
	{
		triggers[number++] = trigger_en;
		previous = trigger_en;
		trigger_en = fn_get_entity_child_succ[trigger_en->type][LIST_TYPE_TRIGS](trigger_en, LIST_TYPE_TRIGS);
		delete_entity_from_parents_child_list(previous, LIST_TYPE_TRIGS);
	}
	bubble_sort(triggers, number, sizeof(ENTITY *), compare_trigger_values);
	previous = NULL;
	for (i = 0; i < number; i++)
	{
		insert_entity_into_parents_child_list(triggers[i], LIST_TYPE_TRIGS, track_en, previous);
		previous = triggers[i];
	}
}

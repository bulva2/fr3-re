/* \fr3\source\entity\session\ss_init.c: initialise_session_entity, initialise_session_data and
   initialise_director_dependant_session_data are FR2's names, the other is ours. */

#include <string.h>
#include <debug.h>
#include <file_tag.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <gametype.h>
#include <soundeff.h>

extern int get_game_skill_level(void);
extern void initialise_car_catchup_values(ENTITY *car);
extern ENTITY *get_session_entity(void);
extern float get_standard_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_racing_line_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_drafting_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_overtake_ai_mod_tuning_value(char *name, int car_group, int index);

void initialise_session_cars(void);

// FUNCTION: 0x4ebf30
void initialise_session_entity(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset(((SESSION_ENTITY *)en->data)->data_40, 0, sizeof(SESSION_ENTITY) - 0x40);
	insert_entity_into_parents_child_list(en, LIST_TYPE_SESSION, get_world_entity(), NULL);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_MISC], NULL);
	((SESSION_ENTITY *)en->data)->data_valid_flag = 0;
	((SESSION_ENTITY *)en->data)->data_58 = 0;
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4ebfa0
void initialise_session_data(ENTITY *session_en, int number_of_players, int car_group)
{
	TAG_MEMORY_FILE *tag_file_ptr;
	float value = 0.0f;

	((SESSION_ENTITY *)session_en->data)->data_valid_flag = 1;
	if (get_gameflow_gameplay_type() == 7)
		((SESSION_ENTITY *)session_en->data)->racing_line_visible_flag = 1;
	else
		((SESSION_ENTITY *)session_en->data)->racing_line_visible_flag = 0;
	((SESSION_ENTITY *)session_en->data)->number_of_players = number_of_players;
	((SESSION_ENTITY *)session_en->data)->speed_limit = 200.0f;
	((SESSION_ENTITY *)session_en->data)->race_timer = 2.25f;
	if (number_of_players > 0)
		((SESSION_ENTITY *)session_en->data)->difficulty_level = get_game_skill_level();
	else
		((SESSION_ENTITY *)session_en->data)->difficulty_level = 2;
	tag_file_ptr = load_game_tag_memory_file(0x2b, "gamedata", 0, application_file_tags, 0x16b);
	while (1)
	{
		int tag = get_next_file_tag(tag_file_ptr, 2);

		switch (tag)
		{
			char *track_name;
			int game_type;

			case FILE_TAG_END:
				close_game_tag_memory_file(0x2b, tag_file_ptr);
				game_type = get_gameflow_gameplay_type();
				track_name = get_gameflow_track_name();
				if (game_type == 1 || game_type == 8 || game_type == 3 || game_type == 2 || game_type == 5)
					value = get_standard_ai_mod_tuning_value(track_name, car_group, ((SESSION_ENTITY *)session_en->data)->difficulty_level);
				else if (game_type == 7)
					value = get_racing_line_ai_mod_tuning_value(track_name, car_group, ((SESSION_ENTITY *)session_en->data)->difficulty_level);
				else if (game_type == 6)
					value = get_drafting_ai_mod_tuning_value(track_name, car_group, ((SESSION_ENTITY *)session_en->data)->difficulty_level);
				else if (game_type == 4)
					value = get_overtake_ai_mod_tuning_value(track_name, car_group, ((SESSION_ENTITY *)session_en->data)->difficulty_level);
				((SESSION_ENTITY *)session_en->data)->ai_tuning_value = value;
				initialise_session_cars();
				return;
			case FILE_TAG_DIFFICULTY_LEVEL:
				{
					int difficulty_level = get_next_file_enum(tag_file_ptr, difficulty_level_type_names, 4);
					float first;
					float second;

					tag = get_next_file_tag(tag_file_ptr, 2);
					first = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][11] = first;
					tag = get_next_file_tag(tag_file_ptr, 2);
					first = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][12] = first;
					tag = get_next_file_tag(tag_file_ptr, 2);
					first = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][0] = first;
					tag = get_next_file_tag(tag_file_ptr, 2);
					first = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][1] = first;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][2] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][3] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][4] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][5] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][6] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][7] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][8] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][9] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					second = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][10] = second;
					tag = get_next_file_tag(tag_file_ptr, 2);
					value = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][13] = value;
					tag = get_next_file_tag(tag_file_ptr, 2);
					value = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][14] = value;
					tag = get_next_file_tag(tag_file_ptr, 2);
					value = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][15] = value;
					tag = get_next_file_tag(tag_file_ptr, 2);
					value = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][16] = value;
					tag = get_next_file_tag(tag_file_ptr, 2);
					value = get_next_file_float(tag_file_ptr);
					((SESSION_ENTITY *)session_en->data)->difficulty[difficulty_level][17] = value;
				}
				break;
			case FILE_TAG_MULTIPLAYER_CATCHUP_LEADER_POWER_ADJUSTMENT:
				value = get_next_file_float(tag_file_ptr);
				((SESSION_ENTITY *)session_en->data)->catchup_leader_power_adjustment = value;
				break;
			case FILE_TAG_MULTIPLAYER_CATCHUP_LOSER_POWER_ADJUSTMENT:
				value = get_next_file_float(tag_file_ptr);
				((SESSION_ENTITY *)session_en->data)->catchup_loser_power_adjustment = value;
				break;
			case FILE_TAG_MULTIPLAYER_CATCHUP_MAX_RANGE:
				value = get_next_file_float(tag_file_ptr);
				((SESSION_ENTITY *)session_en->data)->catchup_max_range = value;
				break;
			case FILE_TAG_MULTIPLAYER_CATCHUP_MIN_RANGE:
				value = get_next_file_float(tag_file_ptr);
				((SESSION_ENTITY *)session_en->data)->catchup_min_range = value;
				break;
			default:
#line 346 "\fr3\source\entity\session\ss_init.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown tag %d", tag);
				break;
		}
	}
}

// FUNCTION: 0x4ec440
void initialise_session_cars(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *car;

	for (car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR); car;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR))
		if (((CAR_ENTITY *)car->data)->control_type != 5)
			initialise_car_catchup_values(car);
}

// FUNCTION: 0x4ec4a0
void initialise_director_dependant_session_data(ENTITY *session_en)
{
	((SESSION_ENTITY *)session_en->data)->data_5c = 0;
	((SESSION_ENTITY *)session_en->data)->data_60_1 = 0;
	((SESSION_ENTITY *)session_en->data)->data_70 = 0;
	((SESSION_ENTITY *)session_en->data)->data_74 = 0;
}

/* \fr3\source\entity\people\driver\ai\behave\bh_game.c (file name ours): what a computer driver does in the game types that FR2
   didn't have: when it uses its boosts, how it lets the car behind draft or take over the relay, and how it blocks a car that
   wants to overtake. Names are ours. Original range 0x4ea120-0x4eada5. */

#include <math.h>
#include <float.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <ai.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))

/* How much a computer driver wants to use a boost: it does at 1. */
#define BOOST_DESIRE(car_en) (((CAR_ENTITY *)(car_en)->data)->boost_desire)

#define CAR_WIDTH(car_en) (((CAR_BODY_DATA *)((CAR_ENTITY *)(car_en)->data)->car_data->body)->width)

/* The track being raced on; known members only. */
typedef struct
{
	char data_0[0x28];
	float *track_width;						/* at each vertex */
	float *racing_line_offset;
	float *radius;							/* negative in a turn to the other side */
	char data_34[0xc];
	float vertex_spacing;
	char data_44[0x4];
	float length;
	float one_over_length;
	char data_50[0x44];
	int number_of_vertices;
} TRACK_DATA;

/* Known members only. */
typedef struct
{
	char data_0[0x4c];
	float width;
} CAR_BODY_DATA;

extern TRACK_DATA *do_not_use_externd_ai_track;

extern int get_gameflow_number_of_laps(void);						/* the race's number of laps */
extern float normalise_interpolant(float interpolant);		/* normalise_interpolant */
extern void use_car_boost(ENTITY *car_en);			/* use_car_boost */
extern int behave_stop(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void calc_braking_time_and_distance(ENTITY *en, float current_speed, float target_speed, float max_dcc, float dcc_avail,
	float time_to_max_braking, float *lookahead_time, float *lookahead_distance);
extern float get_car_offset_from_centre_line(ENTITY *car_en);			/* get_car_offset_from_centre_line */
extern float get_track_distance_between_car_and_car_ahead(ENTITY *car_en, ENTITY *car_ahead_en);	/* get_track_distance_between_car_and_car_ahead */
extern ENTITY *get_nearest_car_to_car(ENTITY *car_en, int direction);
extern ENTITY *relay_get_next_car(ENTITY *car_en);
extern ENTITY *relay_get_current_car(ENTITY *car_en);
extern float relay_get_handover_offset(ENTITY *car_en);
extern int calc_current_vertex(float interpolant, int vertex);
extern float get_racing_line_offset_from_interpolant(float interpolant, int vertex);

// FUNCTION: 0x4ea120
void initialise_boost_desire(ENTITY *car_en)
{
	BOOST_DESIRE(car_en) = -5.0f;
}

// FUNCTION: 0x4ea130
int is_track_ahead_straight(ENTITY *car_en)
{
	int number_of_vertices = do_not_use_externd_ai_track->number_of_vertices;
	int done = 0;
	float distance = 0.0f;
	int vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
	int straight = 0;

	while (!done)
	{
		distance = distance + do_not_use_externd_ai_track->vertex_spacing;
		if ((float)fabs(do_not_use_externd_ai_track->radius[vertex]) < 50.0f)
			done = 1;
		else if (distance >= 250.0f)
		{
			straight = 1;
			done = 1;
		}
		vertex++;
		if (vertex >= number_of_vertices)
			vertex = 0;
	}
	return straight;
}

// FUNCTION: 0x4ea1b0
ENTITY *get_nearest_player_car(ENTITY *car_en)
{
	ENTITY *session = get_session_entity();
	ENTITY *nearest_car = 0;
	float interpolant = ((CAR_ENTITY *)car_en->data)->total_interpolant;
	float nearest_distance = FLT_MAX;
	int number_of_players = ((SESSION_ENTITY *)session->data)->number_of_players;
	int loop;

	for (loop = 0; loop < number_of_players; loop++)
	{
		ENTITY *player_car = ((SESSION_ENTITY *)session->data)->player_cars[loop];

		if (player_car != car_en)
		{
			float distance = (float)fabs(interpolant - ((CAR_ENTITY *)player_car->data)->total_interpolant);

			if (distance < nearest_distance)
			{
				nearest_distance = distance;
				nearest_car = player_car;
			}
		}
	}
	return nearest_car;
}

// FUNCTION: 0x4ea230
void reset_boost_desire(ENTITY *car_en)
{
	float desire = BOOST_DESIRE(car_en);

	desire = (float)fabs(desire);
	desire -= (int)desire;
	desire = -desire;
	BOOST_DESIRE(car_en) = desire;
}

// FUNCTION: 0x4ea280
int update_boost_desire(ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	ENTITY *player_car;
	float total_interpolant;
	float increase;
	CAR_CONTROL *control = ((CAR_ENTITY *)car_en->data)->car_model;
	int result = 0;
	float distance;

	total_interpolant = ((CAR_ENTITY *)car_en->data)->total_interpolant;
	if (control->boost == 0.0f && total_interpolant > 0.0f)
	{
		int number_of_boosts = ((CAR_ENTITY *)car_en->data)->number_of_boosts;
		int near_player;
		float factor;
		int straight;
		float ratio;
		float limit;
		float desire = BOOST_DESIRE(car_en);
		float start;

		increase = 0.0f;
		near_player = 0;
		factor = 1.0f;
		if (number_of_boosts >= 1)
		{
			float share = (float)(1.0 / number_of_boosts);

			factor = ((CAR_ENTITY *)car_en->data)->interpolant / share;
			factor = MAX(0.5f, factor);
		}
		if (number_of_boosts > 1 && ((CAR_ENTITY *)car_en->data)->interpolant >= 0.75f)
			increase *= 2.0f;
		straight = is_track_ahead_straight(car_en);
		result = 0;
		player_car = get_nearest_player_car(car_en);
		if (player_car)
		{
			CAR_CONTROL *player_control = ((CAR_ENTITY *)player_car->data)->car_model;
			float closeness;
			float strength;

			distance = (total_interpolant - ((CAR_ENTITY *)player_car->data)->total_interpolant) * do_not_use_externd_ai_track->length;
			ratio = (float)fabs(distance) * 0.0125f;
			closeness = CLAMP(ratio, 0.0f, 1.0f);
			strength = 1.0f - closeness;
			if (strength > 0.0f)
				increase += game_delta_time * 0.125f;
			start = do_not_use_externd_ai_track->one_over_length * 250.0f;
			limit = get_gameflow_number_of_laps() - start;
			if (((CAR_ENTITY *)car_en->data)->total_interpolant > limit)
				increase += 1.0f * game_delta_time * strength;
			if (player_control->boost > 0.0f)
				increase += game_delta_time * 0.5f * strength;
			if (distance > 0.0f && distance < 50.0f)
			{
				increase += game_delta_time * (1.0f / 4.5f) * strength;
				near_player = 1;
			}
			else if (distance > -50.0)
			{
				increase += game_delta_time * 0.25f * strength;
				near_player = 1;
			}
			else if (distance < -75.0)
			{
				increase += game_delta_time * (4.0f / 3.0f);
			}
			increase *= factor;
			{
				float new_desire = desire + increase;

				if (new_desire > 0.9f)
				{
					if (straight)
					{
						if (near_player)
						{
							if (distance > -150.0 && distance < 100.0f)
								desire = new_desire;
						}
						else
							desire = new_desire;
					}
				}
				else
					desire = new_desire;
			}
		}
		if (desire >= 1.0f)
		{
			double value = desire;

			value -= 10.0;
			desire = (float)value;
			result = 1;
		}
		BOOST_DESIRE(car_en) = desire;
	}
	return result;
}

// FUNCTION: 0x4ea540
void update_ai_boost_use(ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	if (update_boost_desire(car_en, perceptions))
		use_car_boost(car_en);
}

/* How far the racing line will move sideways in the next second. */
// FUNCTION: 0x4ea560
float get_offset_from_racing_line_ahead(ENTITY *car_en, float offset)
{
	int vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
	float target_offset = ((CAR_ENTITY *)car_en->data)->racing_line_offset + offset;
	float interpolant = ((CAR_ENTITY *)car_en->data)->speed * do_not_use_externd_ai_track->one_over_length
		+ ((CAR_ENTITY *)car_en->data)->total_interpolant;

	interpolant = normalise_interpolant(interpolant);
	vertex = calc_current_vertex(interpolant, vertex);
	return target_offset - get_racing_line_offset_from_interpolant(interpolant, vertex);
}

// FUNCTION: 0x4ea5d0
int follow_car_ahead(ENTITY *car_en, ENTITY *car_ahead_en, AI_PERCEPTION *perceptions, AI_ACTION *action, int always)
{
	int result = 0;
	float new_gap;
	float old_offset;
	int vertex_ahead;
	float car_ahead_offset;
	CAR_ENTITY *car;
	int control_type;

	if (((CAR_ENTITY *)car_ahead_en->data)->total_interpolant > ((CAR_ENTITY *)car_en->data)->total_interpolant)
	{
		CAR_ENTITY *obstacle;
		float gap;
		int follow;
		float limit;
		float car_width;
		int vertex;
		float distance;
		float half_width;

		vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
		distance = (float)fabs((((CAR_ENTITY *)car_ahead_en->data)->total_interpolant
			- ((CAR_ENTITY *)car_en->data)->total_interpolant) * do_not_use_externd_ai_track->length);
		follow = do_not_use_externd_ai_track->radius[vertex] > 100.0f;
		follow |= 0.0f < distance && distance < 30.0f;
		if (always || follow)
		{
			float track_width;
			float car_offset;
			float max_offset;

			vertex_ahead = ((CAR_ENTITY *)car_ahead_en->data)->current_vertex;
			car_width = CAR_WIDTH(car_en);
			car_offset = get_car_offset_from_centre_line(car_en);
			car_ahead_offset = get_car_offset_from_centre_line(car_ahead_en);
			track_width = MIN(do_not_use_externd_ai_track->track_width[vertex_ahead], do_not_use_externd_ai_track->track_width[vertex]);
			limit = track_width * 0.5f;
			half_width = car_width * 0.5f;
			limit -= half_width;
			old_offset = action->desired_offset;
			if (always || (float)fabs(car_ahead_offset) < limit)
			{
				action->desired_offset = car_ahead_offset - car_offset;
				car = car_en->data;
				action->desired_offset += car->offset;
				max_offset = (CLAMP(((CAR_ENTITY *)car_en->data)->speed, 10.0f, 30.0f) - 10.0f) * 0.05f;
				max_offset *= max_offset;
				max_offset = (float)fabs(max_offset * action->desired_offset);
				/* Never used again: the compiler drops the assignment and only its test is left in the exe. What is assigned is a guess
				   (it reads something at `vertex`, which decides the stack slots). */
				if (max_offset > limit)
					limit = do_not_use_externd_ai_track->track_width[vertex] * 0.5f;
				action->desired_offset = CLAMP(action->desired_offset, -max_offset, max_offset);
				if (perceptions->obstacle_alongside)
				{
					gap = get_car_offset_from_centre_line(perceptions->obstacle) - car_offset;
					new_gap = car_offset + action->desired_offset - car_ahead_offset;
					control_type = ((CAR_ENTITY *)perceptions->obstacle->data)->control_type;
					if ((0.0f < gap && new_gap < car_width) || (gap < 0.0f && new_gap < car_width))
					{
						obstacle = perceptions->obstacle->data;
						if (obstacle->total_interpolant > ((CAR_ENTITY *)car_en->data)->total_interpolant)
						{
							if (1 == control_type)
							{
								float speed = obstacle->speed - 5.0f;

								action->speed_limit = MAX(speed, 10.0f);
							}
						}
						else
							action->speed_limit = obstacle->speed + 20.0f;
						action->desired_offset = get_offset_from_racing_line_ahead(car_en, ((CAR_ENTITY *)car_en->data)->offset);
					}
				}
			}
			else
				action->desired_offset = old_offset;
			result = 0;
		}
		else
		{
			action->desired_offset = 0.0f;
			result = 0;
		}
	}
	return result;
}

// FUNCTION: 0x4ea920
void update_relay_car_behaviour(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	ENTITY *leader = relay_get_next_car(car_en);
	float braking_time;
	float distance;
	ENTITY *follower;
	float braking_distance;

	if (!leader)
	{
		follower = relay_get_current_car(car_en);
		if (follower != 0)
			leader = car_en;
	}
	else
		follower = car_en;
	if (follower)
		if (leader != 0)
		{
			float follower_speed = ((CAR_ENTITY *)follower->data)->speed;
			float leader_speed = ((CAR_ENTITY *)leader->data)->speed;
			float relative_speed = leader_speed - follower_speed;

			if (car_en == follower)
			{

				follow_car_ahead(follower, leader, perceptions, action, 1);
				distance = get_track_distance_between_car_and_car_ahead(follower, leader);
				if (10.0f * do_not_use_externd_ai_track->one_over_length >= distance || do_not_use_externd_ai_track->length * 0.5f <= distance)
					action->speed_limit = 0.0f;
				else
				{

					action->speed_limit = FLT_MAX;
					calc_braking_time_and_distance(follower, follower_speed, leader_speed, ((CAR_ENTITY *)follower->data)->maximum_deceleration,
						((CAR_ENTITY *)follower->data)->maximum_deceleration, 0.0f, &braking_time, &braking_distance);
					if (braking_distance > 0.0f)
						if (distance - 10.0f < braking_distance)
							action->speed_limit = 0.0f;
				}
			}
			else
			{
				float speed = ((CAR_ENTITY *)car_en->data)->speed;
				float interpolant;
				float line_offset;
				int vertex;
				float ahead = MAX(1.0f, speed);

				interpolant = ((CAR_ENTITY *)car_en->data)->interpolant + ahead * do_not_use_externd_ai_track->one_over_length;
				interpolant = normalise_interpolant(interpolant);
				vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
				vertex = calc_current_vertex(interpolant, vertex);
				line_offset = do_not_use_externd_ai_track->racing_line_offset[vertex];
				action->desired_offset = relay_get_handover_offset(car_en) - line_offset;
				if (((CAR_ENTITY *)leader->data)->total_interpolant - ((CAR_ENTITY *)follower->data)->total_interpolant
					> do_not_use_externd_ai_track->one_over_length * 30.0f)
				{
					if (relative_speed > -5.0)
						action->speed_limit = ((CAR_ENTITY *)follower->data)->speed - 2.5f;
				}
				else
					action->speed_limit = 15.0f;
				action->speed_limit = CLAMP(action->speed_limit, 25.0f, FLT_MAX);
			}
		}
}

// FUNCTION: 0x4eab80
void block_overtaking_car(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float max_offset;
	ENTITY *car_behind;
	float limit;
	float car_behind_offset;
	float car_offset;
	float factor;
	float track_width;
	float deceleration;
	float distance;
	ENTITY *session;

	session = get_session_entity();
	car_behind = get_nearest_car_to_car(car_en, 2);
	if (((CAR_ENTITY *)car_behind->data)->control_type == 5 && (distance = (float)fabs((((CAR_ENTITY *)car_en->data)->total_interpolant
		- ((CAR_ENTITY *)car_behind->data)->total_interpolant) * do_not_use_externd_ai_track->length)) < 200.0f)
	{
		float old_offset;
		float car_width;
		unsigned int vertex;
		unsigned int vertex_behind;
		float speed;
		float half_width;

		vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
		vertex_behind = ((CAR_ENTITY *)car_behind->data)->current_vertex;
		car_width = CAR_WIDTH(car_en);
		car_offset = get_car_offset_from_centre_line(car_en);
		car_behind_offset = get_car_offset_from_centre_line(car_behind);
		track_width = MIN(do_not_use_externd_ai_track->track_width[vertex_behind], do_not_use_externd_ai_track->track_width[vertex]);
		old_offset = action->desired_offset;
		limit = track_width * 0.5f;
		half_width = car_width * 0.5f;
		limit -= half_width;
		if ((float)fabs(car_behind_offset) < limit)
		{
			action->desired_offset = car_behind_offset - car_offset;
			if (((CAR_ENTITY *)car_en->data)->speed < 10.0f)
				speed = 10.0f;
			else
				speed = ((CAR_ENTITY *)car_en->data)->speed > 30.0f ? 30.0f : ((CAR_ENTITY *)car_en->data)->speed;
			max_offset = (speed - 10.0f) * 0.05f;
			max_offset = (float)fabs(max_offset * max_offset * ((SESSION_ENTITY *)session->data)->ai_tuning_value
				* action->desired_offset);
			/* source uncertain: never used again, only the first test is left in the exe. The second one is always true (unsigned) and leaves
			   no code; as a use of `vertex` it decides the stack slots. */
			if (max_offset > limit && vertex >= 0)
				limit = max_offset;
			action->desired_offset = CLAMP(action->desired_offset, -max_offset, max_offset);
		}
		else
			action->desired_offset = old_offset;
	}
	action->speed_limit = 30.0f;
	factor = ((SESSION_ENTITY *)session->data)->difficulty[((SESSION_ENTITY *)session->data)->difficulty_level][15];
	deceleration = ((CAR_ENTITY *)car_en->data)->maximum_deceleration * factor;
	((CAR_ENTITY *)car_en->data)->maximum_deceleration = MAX(deceleration, 7.0f);
}

// FUNCTION: 0x4eada0
int behave_stop_wrapper(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	return behave_stop(car_en, perceptions, action);
}

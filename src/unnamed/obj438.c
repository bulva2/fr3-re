/* Object 438: one function at 0x4ec8b0; original name and file unknown (names are addresses). */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>
#include <linklist.h>
#include <db_track.h>
#include <gd_funcs.h>
#include <replay.h>
#include "../fr3/source/database/db_car.h"

extern LINKED_LIST_ELEMENT *get_gameflow_current_track_element(void);
extern int insert_highscore_into_highscore_table(TRACK_HIGHSCORES *highscores, wchar_t *name, int car_name_enum, int car_group, int score);

// FUNCTION: 0x4ec8b0
void insert_session_lap_times_into_highscores(ENTITY *session)
{
	DATABASE_TRACK *track;
	int loop;

	if (get_replay_state() == 1 || get_replay_mode() == 3)
		return;
	track = (DATABASE_TRACK *)(get_gameflow_current_track_element() + 1);
	for (loop = 0; loop < NUMBER_OF_SESSION_PLAYER_CARS; loop++)
	{
		ENTITY *car = ((SESSION_ENTITY *)session->data)->player_cars[loop];

		if (car)
		{
			DATABASE_CAR *car_data = ((CAR_ENTITY *)car->data)->car_data;
			int score = ((CAR_ENTITY *)car->data)->best_lap_time * 1000.0f;
			wchar_t *name = get_driver_profile_high_score_name();
			TRACK_HIGHSCORES *highscores = track->highscores;

			insert_highscore_into_highscore_table(highscores, name, car_data->text_enum, car_data->car_group_type, score);
		}
	}
}

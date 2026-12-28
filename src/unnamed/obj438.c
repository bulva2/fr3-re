/* Object 438: one function at 0x4ec8b0; original name and file unknown (names are addresses). */

#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>

extern int get_replay_mode(void);
extern int get_replay_state(void);
extern void insert_highscore_into_highscore_table(int a, int b, int c, int d, int e);

// FUNCTION: 0x4ec8b0
void insert_session_lap_times_into_highscores(ENTITY *session)
{
	char *data;
	int loop;

	if (get_replay_state() == 1 || get_replay_mode() == 3)
		return;
	data = get_gameflow_current_track_element() + 0x20;
	for (loop = 0; loop < NUMBER_OF_SESSION_PLAYER_CARS; loop++)
	{
		ENTITY *car = ((SESSION_ENTITY *)session->data)->player_cars[loop];

		if (car)
		{
			CAR_DATA_208 *data_208 = ((CAR_ENTITY *)car->data)->data_208;
			int value = (int)(((CAR_ENTITY *)car->data)->best_lap_time * 1000.0f);
			int b = get_driver_profile_high_score_name();
			int a = *(int *)(data + 0x50);

			insert_highscore_into_highscore_table(a, b, data_208->text_enum, data_208->car_group_type, value);
		}
	}
}

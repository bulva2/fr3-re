/* \fr3\source\appsound\as_spch.c: what the game says. Original range 0x51d6f0-0x51de5e. Function names are ours, after
   FR2's pattern. */

#include <string.h>
#include <safestr.h>
#include <debug.h>
#include <soundsys.h>
#include <speech.h>
#include <gametype.h>
#include <gameflow.h>
#include <as_spch.h>
#include <ui_msgbx.h>
#include <replay.h>
#include <gd_funcs.h>
#include <langbase.h>
#include <version.h>

#define SPEECH_FILENAME_LENGTH 256

enum CAR_GROUP_TYPES
{
	CAR_GROUP_TYPE_INVALID,
	CAR_GROUP_TYPE_CLASSIC,
	CAR_GROUP_TYPE_MODERN,
	CAR_GROUP_TYPE_OFFROAD,
	CAR_GROUP_TYPE_PERFORMANCE,
	CAR_GROUP_TYPE_VINTAGE
};

enum CHALLENGE_THEME_TYPES
{
	CHALLENGE_THEME_TYPE_INVALID,
	CHALLENGE_THEME_TYPE_CONCEPTS,
	CHALLENGE_THEME_TYPE_GENERATIONS,
	CHALLENGE_THEME_TYPE_GTS,
	CHALLENGE_THEME_TYPE_MUSTANGS,
	CHALLENGE_THEME_TYPE_SVT,
	CHALLENGE_THEME_TYPE_THUNDERBIRDS,
	CHALLENGE_THEME_TYPE_TRUCKS
};

enum DRIVER_RATING_TYPES
{
	DRIVER_RATING_TYPE_INVALID,
	DRIVER_RATING_TYPE_ROOKIE,
	DRIVER_RATING_TYPE_AMATEUR,
	DRIVER_RATING_TYPE_SEMI_PRO,
	DRIVER_RATING_TYPE_PRO,
	DRIVER_RATING_TYPE_EXPERT,
	DRIVER_RATING_TYPE_FORD_LEGEND
};

enum TRACK_GROUP_TYPES
{
	TRACK_GROUP_TYPE_INVALID,
	TRACK_GROUP_TYPE_ALASKA,
	TRACK_GROUP_TYPE_ARENA,
	TRACK_GROUP_TYPE_ENGLAND,
	TRACK_GROUP_TYPE_JAPAN,
	TRACK_GROUP_TYPE_OVAL,
	TRACK_GROUP_TYPE_PACIFIC
};

/* the voice used for a language */
typedef struct
{
	int language;
	char *name;
} SPEECH_LANGUAGE;

SPEECH_LANGUAGE speech_languages[] =
{
	{ 0, "english" },
	{ 1, "english" },
	{ 2, "english" },
	{ 3, "german" },
	{ 4, "english" },
	{ 5, "english" },
	{ 6, "english" },
#ifndef FR3_INT
	{ 7, "english" },
	{ 8, "english" },
#endif
	{ -1, "" }
};
SOUND_BANK application_speech_bank = { SOUND_BANK_TYPE_INVALID };
int application_speech_loaded = 1;

SOUND_ID application_speech[NUM_SPEECH_EVENTS];

// FUNCTION: 0x51d6f0
void initialise_application_speech(void)
{
	char directory[SPEECH_FILENAME_LENGTH];
	char *name = get_speech_language_name(get_current_language());

	if (strlen(name) > 0)
	{
		int loop;

		safe_strcpy(directory, SPEECH_FILENAME_LENGTH, "SND\\SPEECH");
		safe_strcat(directory, SPEECH_FILENAME_LENGTH, "\\");
		safe_strcat(directory, SPEECH_FILENAME_LENGTH, name);
		application_speech_bank = load_speech_bank_file(directory, name);

		for (loop = SPEECH_SAMPLE_INVALID + 1; loop < NUM_SPEECH_EVENTS; loop++)
			application_speech[loop] = find_speech(application_speech_bank, speech_event_type_names[loop]);

		application_speech_loaded = 1;
	}
	else
		application_speech_loaded = 0;
}

// FUNCTION: 0x51d7c0
void deinitialise_application_speech(void)
{
	application_speech_loaded = 0;
	memset(&application_speech_bank, 0xff, sizeof(application_speech_bank));
}

// FUNCTION: 0x51d7f0
char *get_speech_language_name(int language)
{
	int loop = 0;

	while (speech_languages[loop].language != language)
	{
		if (speech_languages[loop].language == -1)
		{
#line VERSION(153, 149) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("TRANSLAT: Unable to find speech filename for language index %d", language);
		}
		else
			loop++;
	}

	return speech_languages[loop].name;
}

// FUNCTION: 0x51d850
void play_application_direct_speech(int speech)
{
	if (!application_speech_loaded)
		return;
	if (get_speech_playing())
		stop_speech();
	play_speech(application_speech[speech]);
}

// FUNCTION: 0x51d880
void play_application_ingame_speech(int speech, int always)
{
	if (!application_speech_loaded)
		return;
	if (get_replay_mode() == 3)
		return;
	if (always || get_gameflow_gameflow_type() != 3)
	{
		if (get_speech_playing())
			stop_speech();
		play_speech(application_speech[speech]);
	}
}

// FUNCTION: 0x51d8d0
void stop_application_speech(void)
{
	stop_speech();
	deactivate_a_popup_box();
}

// FUNCTION: 0x51d8e0
void load_application_speech(int speech)
{
	if (application_speech_loaded)
		load_speech(application_speech[speech]);
}

// FUNCTION: 0x51d900
void load_application_countdown_speech(void)
{
	load_application_speech(SPEECH_EVENT_TYPE_RACE_START_THREE);
	load_application_speech(SPEECH_EVENT_TYPE_RACE_START_TWO);
	load_application_speech(SPEECH_EVENT_TYPE_RACE_START_ONE);
	load_application_speech(SPEECH_EVENT_TYPE_RACE_START_GO);
}

// FUNCTION: 0x51d940
void play_application_speech_car_group(int type)
{
	int speech = SPEECH_SAMPLE_INVALID;

	switch (type)
	{
		case CAR_GROUP_TYPE_CLASSIC:
			speech = SPEECH_EVENT_TYPE_UI_COLL_CLASSIC;
			break;
		case CAR_GROUP_TYPE_MODERN:
			speech = SPEECH_EVENT_TYPE_UI_COLL_MODERN;
			break;
		case CAR_GROUP_TYPE_OFFROAD:
			speech = SPEECH_EVENT_TYPE_UI_COLL_OFFROAD;
			break;
		case CAR_GROUP_TYPE_PERFORMANCE:
			speech = SPEECH_EVENT_TYPE_UI_COLL_PERFORMANCE;
			break;
		case CAR_GROUP_TYPE_VINTAGE:
			speech = SPEECH_EVENT_TYPE_UI_COLL_VINTAGE;
			break;
		default:
#line VERSION(299, 295) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("invalid theme type %d", type);
			break;
	}

	play_application_direct_speech(speech);
}

// FUNCTION: 0x51d9d0
void play_application_speech_track_group(int type)
{
	int speech = SPEECH_SAMPLE_INVALID;

	switch (type)
	{
		case TRACK_GROUP_TYPE_ALASKA:
			speech = SPEECH_EVENT_TYPE_TRACK_CATEGORY_ARCTIC_BREEZE;
			break;
		case TRACK_GROUP_TYPE_ENGLAND:
			speech = SPEECH_EVENT_TYPE_TRACK_CATEGORY_COLONIAL_RUN;
			break;
		case TRACK_GROUP_TYPE_JAPAN:
			speech = SPEECH_EVENT_TYPE_TRACK_CATEGORY_ASUKA_BATTLE;
			break;
		case TRACK_GROUP_TYPE_OVAL:
			speech = SPEECH_EVENT_TYPE_TRACK_CATEGORY_RACEWAYS;
			break;
		case TRACK_GROUP_TYPE_PACIFIC:
			speech = SPEECH_EVENT_TYPE_TRACK_CATEGORY_PACIFIC_DRIVE;
			break;
		default:
#line VERSION(356, 352) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("invalid theme type %d", type);
			break;
	}

	play_application_direct_speech(speech);
}

// FUNCTION: 0x51da60
void play_application_speech_theme(int type)
{
	int speech = SPEECH_SAMPLE_INVALID;

	switch (type)
	{
		case CHALLENGE_THEME_TYPE_CONCEPTS:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_CONCEPT;
			break;
		case CHALLENGE_THEME_TYPE_GENERATIONS:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_GENERATIONS;
			break;
		case CHALLENGE_THEME_TYPE_GTS:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_GT;
			break;
		case CHALLENGE_THEME_TYPE_MUSTANGS:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_MUSTANG;
			break;
		case CHALLENGE_THEME_TYPE_SVT:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_SVT;
			break;
		case CHALLENGE_THEME_TYPE_THUNDERBIRDS:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_TBIRD;
			break;
		case CHALLENGE_THEME_TYPE_TRUCKS:
			speech = SPEECH_EVENT_TYPE_UI_CHALL_TRUCK;
			break;
		default:
#line VERSION(424, 420) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("invalid theme type %d", type);
			break;
	}

	play_application_direct_speech(speech);
}

// FUNCTION: 0x51db10
void play_application_speech_reward(int type)
{
	int speech = SPEECH_SAMPLE_INVALID;

	switch (type)
	{
		case 1:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_CAR;
			break;
		case 2:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_CHALLENGE;
			break;
		case 3:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_COMPETITION;
			break;
		case 4:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_CUP;
			break;
		case 5:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_RACE_TYPE;
			break;
		case 6:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_LIVERY_PACK;
			break;
		case 7:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_MOVIE;
			break;
		case 8:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_PIC_PACK;
			break;
		case 9:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_SHIELD;
			break;
		case 10:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_TOKEN;
			break;
		case 11:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_TRACK;
			break;
		case 12:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_TROPHY;
			break;
		default:
#line VERSION(518, 514) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("REWRDS.C : Not a valid reward type");
			break;
	}

	play_application_direct_speech(speech);
}

// FUNCTION: 0x51dc40
void play_application_speech_current_gamemode_intro(void)
{
	int type = get_gameflow_gameplay_type();

	switch (type)
	{
		case GAME_TYPE_RACING:
		case GAME_TYPE_RACING_BOOST:
		case GAME_TYPE_ELIMINATION:
		case GAME_TYPE_OVERTAKE:
		case GAME_TYPE_DUEL:
		case GAME_TYPE_RELAY:
		case GAME_TYPE_TIMEATTACK:
			break;
		case GAME_TYPE_DRAFTING:
			play_application_direct_speech(SPEECH_EVENT_TYPE_DRAFT_INTRO);
			break;
		case GAME_TYPE_DRIVING_SKILLS:
			play_application_direct_speech(SPEECH_EVENT_TYPE_DRIVING_SKILLS_INTRO);
			break;
		case GAME_TYPE_RACELINE:
			play_application_direct_speech(SPEECH_EVENT_TYPE_RACELINE_INTRO);
			break;
		case GAME_TYPE_SECONDS_OUT:
			play_application_direct_speech(SPEECH_EVENT_TYPE_SECONDS_OUT_INTRO);
			break;
		default:
#line VERSION(582, 578) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal gameplay type %d", type);
			break;
	}
}

// FUNCTION: 0x51dcc0
void play_application_speech_laps_to_go(int laps)
{
	if (laps == 1)
		play_application_ingame_speech(SPEECH_EVENT_TYPE_LAPS_TO_GO_FINAL, 0);
}

// FUNCTION: 0x51dce0
void play_application_speech_three(void)
{
	play_application_direct_speech(SPEECH_EVENT_TYPE_RACE_START_THREE);
}

// FUNCTION: 0x51dcf0
void play_application_speech_two(void)
{
	play_application_direct_speech(SPEECH_EVENT_TYPE_RACE_START_TWO);
}

// FUNCTION: 0x51dd00
void play_application_speech_one(void)
{
	play_application_direct_speech(SPEECH_EVENT_TYPE_RACE_START_ONE);
}

// FUNCTION: 0x51dd10
void play_application_speech_go(void)
{
	play_application_direct_speech(SPEECH_EVENT_TYPE_RACE_START_GO);
}

// FUNCTION: 0x51dd30
void play_application_speech_start(int type)
{
	int speech = SPEECH_SAMPLE_INVALID;

	switch (type)
	{
		case 1:
			speech = SPEECH_EVENT_TYPE_GM_MISC_GOOD_START;
			break;
		case 2:
			speech = SPEECH_EVENT_TYPE_GM_MISC_OVER_REVS;
			break;
		case 3:
			speech = SPEECH_EVENT_TYPE_GM_MISC_SHORT_REVS;
			break;
		case 4:
			speech = SPEECH_EVENT_TYPE_GM_MISC_SUPER_START;
			break;
		default:
#line VERSION(745, 741) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("invalid Super Start type %d", type);
			break;
	}

	play_application_ingame_speech(speech, 0);
}

// FUNCTION: 0x51ddb0
void play_application_speech_driver_rating(void)
{
	int type = get_driver_profile_driver_rating();
	int speech = SPEECH_SAMPLE_INVALID;

	switch (type)
	{
		case DRIVER_RATING_TYPE_AMATEUR:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_DR_TO_AMATEUR;
			break;
		case DRIVER_RATING_TYPE_SEMI_PRO:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_DR_TO_SEMIPRO;
			break;
		case DRIVER_RATING_TYPE_PRO:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_DR_TO_PRO;
			break;
		case DRIVER_RATING_TYPE_EXPERT:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_DR_TO_EXPERT;
			break;
		case DRIVER_RATING_TYPE_FORD_LEGEND:
			speech = SPEECH_EVENT_TYPE_UNLOCKED_DR_TO_LEGEND;
			break;
		default:
#line VERSION(807, 803) "\fr3\source\appsound\as_spch.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("invalid Driver Rating type %d", type);
			break;
	}

	play_application_ingame_speech(speech, 0);
}

// FUNCTION: 0x51de30
void play_application_speech_welcome(void)
{
	if (get_sound_system_speech_master_volume() > 0.7f)
		set_sound_system_speech_master_volume(0.5f);
	play_application_direct_speech(SPEECH_EVENT_TYPE_FR3_WELCOME);
}

/* \fr3\source\unlock\unlock.c: what the player has unlocked. Header name is ours. */
#ifndef UNLOCK_H
#define UNLOCK_H

typedef enum REWARD_TYPES
{
	REWARD_TYPE_INVALID,
	REWARD_TYPE_CAR,
	REWARD_TYPE_CHALLENGE,
	REWARD_TYPE_COMPETITION,
	REWARD_TYPE_CUP,
	REWARD_TYPE_GAME_MODE,
	REWARD_TYPE_LIVERY,
	REWARD_TYPE_MOVIE,
	REWARD_TYPE_PICTURE_PACK,
	REWARD_TYPE_SHIELD,
	REWARD_TYPE_TOKEN,
	REWARD_TYPE_TRACK,
	REWARD_TYPE_TROPHY,
	NUM_REWARD_TYPES
} REWARD_TYPES;

extern void set_reward_unlocked(int type, int driver_profile_index, int index, int unlocked);
extern int get_reward_unlocked(int type, int index);
extern int get_profile_reward_unlocked(int type, int driver_profile_index, int index);
extern int get_number_of_unlocked_rewards(int type);
extern int get_number_of_rewards(int type);
extern void lock_all_rewards(int driver_profile_index);
extern void unlock_all_rewards(int type, int driver_profile_index);

#endif

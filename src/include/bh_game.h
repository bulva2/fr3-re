/* \fr3\source\entity\people\driver\ai\behave\bh_game.c: what a computer driver does in the game types that FR2 didn't have: when it uses
   its boosts, how it lets the car behind draft or take over the relay, and how it blocks a car that wants to overtake. Header name is
   ours. */
#ifndef BH_GAME_H
#define BH_GAME_H

#include <ai.h>
#include <entity.h>

extern void initialise_boost_desire(ENTITY *car_en);
extern void update_ai_boost_use(ENTITY *car_en, AI_PERCEPTION *perceptions);
extern void update_relay_car_behaviour(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void block_overtaking_car(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);

#endif

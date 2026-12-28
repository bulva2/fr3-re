/* \fr3\source\replay\replay.c: the player's input in a recording. Header name is ours. */
#ifndef REPLAYIN_H
#define REPLAYIN_H

#include <ent_data.h>
#include <pack.h>

extern void record_model_user_inputs(CAR_MODEL *car_model);
extern int replay_model_user_inputs(CAR_MODEL *car_model);
extern void replay_recording_started_stub(PACK_DATA *pack);
extern void replay_playback_started_stub(PACK_DATA *pack);

#endif

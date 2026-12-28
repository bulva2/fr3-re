/* inputrec.c: records and replays the player's controls at a fixed rate, with the positions quantised to bytes so that a recording plays
   back exactly. Header name is ours. */
#ifndef INPUTREC_H
#define INPUTREC_H

#include <ent_data.h>

extern void record_quantized_model_user_inputs(CAR_MODEL *car_model);
extern void playback_quantized_model_user_inputs(CAR_MODEL *car_model);
extern void set_model_user_unquantized_inputs(CAR_MODEL *car_model, int set_separates);

#endif

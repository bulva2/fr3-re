/* \fr3\source\controls\vibrate\vibrate.c: controller vibration. Header name is ours. */
#ifndef VIBRATE_H
#define VIBRATE_H

#include <ent_data.h>

extern void initialise_vibration_system(void);
extern void deinitialise_vibration_system(void);
extern void reset_vibrations(void);
extern void update_vibrations(void);
extern void update_car_vibrations(CAR_MODEL *state);

#endif

/* \fr3\source\controls\vibrate\vibrate.c: starting a vibration. The rest is in vibrate.h. Header name is ours. */
#ifndef VIBSTART_H
#define VIBSTART_H

struct VIBRATION_STRUCT;

extern struct VIBRATION_STRUCT *start_vibration(int controller, int type, unsigned char looping);

#endif

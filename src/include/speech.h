/* \modules5\sound\pc\speech.c: the speech. Header name is ours; function names from FR2 where it has them. */
#ifndef SPEECH_H
#define SPEECH_H

#include <sndbank.h>

extern SOUND_BANK load_speech_bank_file(char *directory, char *name);
extern SOUND_ID find_speech(SOUND_BANK bank, char *name);
extern void load_speech(SOUND_ID id);
extern int play_speech(SOUND_ID id);
extern int stop_speech(void);
extern void register_speech_finished_callback_function(void (*function)(void));
extern void set_sound_system_speech_master_volume(float volume);
extern float get_sound_system_speech_master_volume(void);
extern int get_speech_playing(void);
extern int update_speech_system(void);

#endif

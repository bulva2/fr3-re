/* \modules5\sound\pc\soundsys.c: the sound system and the sound instances, the copies of samples that are played.
   Header name is ours; function names are from FR2 where it has them. */
#ifndef SOUNDSYS_H
#define SOUNDSYS_H

#include <windows.h>
#include <mmreg.h>
#include <memalloc.h>
#include <sndbank.h>

/* Volume in hundredths of a decibel for each 1/255 of full volume. */
extern int sound_volume_table[256];

extern int initialise_sound_system(void);
extern void deinitialise_sound_system(void);
extern void set_sound_system_active(void);
extern void set_sound_system_inactive(void);
extern int get_sound_system_active(void);
extern int update_sound_system(void);
extern SOUND_BANK load_sound_bank_file(char *directory, char *name);
extern SOUND_ID find_sound_sample(SOUND_BANK bank, char *name);
extern SOUND_SAMPLE *create_sound_instance(MEMORY_POOL pool, struct SOUND_GROUP_STRUCT *group, SOUND_ID id);
extern void destroy_sound_instance(MEMORY_POOL pool, SOUND_SAMPLE *instance);
extern void play_sound_instance(SOUND_SAMPLE *instance, int flags);
extern void stop_sound_instance(SOUND_SAMPLE *instance);
extern void pause_sound_instance(SOUND_SAMPLE *instance);
extern void restart_sound_instance(SOUND_SAMPLE *instance);
extern void resume_sound_instance(SOUND_SAMPLE *instance);
extern void set_sound_instance_priority(SOUND_SAMPLE *instance, float priority);
extern void set_sound_instance_volume(SOUND_SAMPLE *instance, float volume);
extern float get_sound_instance_volume(SOUND_SAMPLE *instance);
extern void set_sound_instance_pan(SOUND_SAMPLE *instance, float pan);
extern void set_sound_instance_frequency(SOUND_SAMPLE *instance, DWORD frequency);
extern void set_sound_instance_user_data(SOUND_SAMPLE *instance, void *user_data);
extern void *get_sound_instance_user_data(SOUND_SAMPLE *instance);
extern int get_system_sound_sample_default_frequency(SOUND_ID id);
extern IDirectSoundBuffer8 *create_sound_buffer(int size, WAVEFORMATEX *format, int is_3d, int has_effects);
extern IDirectSound3DBuffer8 *create_3d_sound_buffer(struct SOUND_GROUP_STRUCT *group, IDirectSoundBuffer8 *buffer);
extern IDirectSoundBuffer8 *clone_sound_buffer(IDirectSoundBuffer8 *buffer);
extern void *lock_sound_buffer(IDirectSoundBuffer8 *buffer);
extern void unlock_sound_buffer(IDirectSoundBuffer8 *buffer, void *data, int size);
extern void set_sound_system_sfx_master_volume(float volume);
extern float get_sound_system_sfx_master_volume(void);
extern void set_sound_system_window(HWND window);

#endif

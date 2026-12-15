/* \modules5\sound\pc\wma.c: plays WMA files (the music) through DirectShow. Header name and names are ours. */
#ifndef WMA_H
#define WMA_H

extern void initialise_wma_system(void);
extern void deinitialise_wma_system(void);
extern void play_wma_file(char *filename);
extern void stop_wma_file(void);
extern void pause_wma_file(void);
extern void resume_wma_file(void);
extern int get_wma_file_playing(void);
extern void set_wma_volume(float volume);
extern void update_wma_system(void);
extern void register_wma_finished_callback_function(void (*function)(void));

#endif

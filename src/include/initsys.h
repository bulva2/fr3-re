/* Setting up the systems the game starts with: called by project.c, gamesys.c and winmain.c. Header name is ours. */
#ifndef INITSYS_H
#define INITSYS_H

#include <stddef.h>
#include <dinput.h>
#include <texgraph.h>
#include <windows.h>

extern void initialise_ui_system(int num_ui_objects);
extern void deinitialise_ui_system(void);
extern void set_ui_system_font_names_array(wchar_t **font_name_array, int size);
extern void initialise_floating_point(void);
extern void set_fpu_precision_53(void);
extern void reset_sound_bank_system(void);
extern void fade_out_music_and_speech(void);
extern void initialise_speech_system(void);
extern void set_speech_system_active(int active);
extern void initialise_ui_objects(void);
extern void deinitialise_ui_objects(void);
extern void initialise_game_seed(void);
extern void initialise_unread_game_seed_value(void);
extern void display_boot_screen(TEXTURE_GRAPHIC_COLLECTION *directory, char *name);
extern void wait_boot_screen(float minimum_time, float maximum_time);
extern void initialise_application_databases(void);
extern void deinitialise_application_databases(void);
extern void initialise_entity_system(int num_entities);
extern void deinitialise_entity_system(void);
extern DWORD get_time_in_tenths_of_milliseconds(void);
extern void deinitialise_timer(void);
extern void initialise_game_systems(void);
extern void deinitialise_game_systems(void);
extern int allocate_user_message(void);
extern void initialise_thread_messages(void);
extern void initialise_application_file_tag_system(void);
extern void set_event_stack_debug_output(int active);
extern void initialise_safe_memory_system(void);
extern void initialise_application_fonts(void);
extern void initialise_cd_audio(void);
extern HRESULT GetDXVersion(DWORD *pdwDirectXVersion, char *strDirectXVersion, int cchDirectXVersion);
extern void initialise_memory_status(void);
extern void seed_random_number_generator(void);
extern int initialise_system_ticks(void);
extern void game_main(int argc, char **argv);

#endif

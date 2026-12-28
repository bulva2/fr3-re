/* Start of the application: the settings the configuration program left in the registry, the command line's switches,
   and the initialisation of every engine system. File name from the exe's strings; the variables' names are ours. */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <debug.h>
#include <safestr.h>
#include <memalloc.h>
#include <gamepool.h>
#include <fpu.h>
#include <screen.h>
#include <soundsys.h>
#include <commandl.h>
#include <mpegsimp.h>
#include <winmain.h>
#include <appset.h>
#include <d3dinfo.h>

#define ERROR_SUCCESS 0
#define ERROR_NO_MORE_ITEMS 259
#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002)
#define KEY_ALL_ACCESS 0xf003f
#define FORMAT_MESSAGE_FROM_SYSTEM 0x1000

typedef void *HKEY;

extern long WINAPI RegOpenKeyExA(HKEY key, const char *sub_key, DWORD options, DWORD access, HKEY *result);
extern long WINAPI RegCloseKey(HKEY key);
extern long WINAPI RegEnumValueA(HKEY key, DWORD index, char *name, DWORD *name_size, DWORD *reserved, DWORD *type, BYTE *data, DWORD *data_size);
extern DWORD WINAPI FormatMessageA(DWORD flags, const void *source, DWORD message, DWORD language, char *buffer, DWORD size, void *arguments);

#define GRAPHICS_OPTION_DYNAMIC_SHADOWS 0x01
#define GRAPHICS_OPTION_ENVIRONMENT_MAPPING 0x02
#define GRAPHICS_OPTION_DEPTH_OF_FIELD 0x04
#define GRAPHICS_OPTION_HEATHAZE 0x08
#define GRAPHICS_OPTION_SPECULAR_BLOOM 0x10

extern int application_visual_range;
extern int movie_streaming_disabled;
extern int movie_sound_enabled;
extern int music_system_active;

extern void set_speech_system_active(int active);
extern void initialise_speech_system(void);
extern void initialise_debug_drawing_system(void);
extern void set_debug_box_mode(int mode);
extern void set_debug_overlay_mode(int mode);
extern void initialise_debug_system(int log_enabled);
extern void suppress_debug_log_timing_info(int flag);
extern void deinitialise_timer(void);
extern void seed_random_number_generator(void);
extern void initialise_game_seed(void);
extern void initialise_unread_game_seed_value(void);
extern void initialise_safe_memory_system(void);
extern void reset_file_system_cd_status(void);
extern void set_maximum_local_players(int value);
extern void initialise_input_system(int devices);
extern void set_fpu_precision_53(void);
extern void initialise_floating_point(void);
extern void get_network_port_setting(void);
extern void get_network_interface_setting(void);
extern void set_network_default_port(void);
extern void set_network_interface_address(void);
extern int initialise_network_system(int unused, float unused_time);
extern void initialise_dirdraw(int a);
extern void set_display_resolution(int width, int height, int colour_depth, int mode);
extern void initialise_movie_system(void);
extern void set_depth_of_field_depth(float x);
extern int initialise_graphics_system(void);
extern void initialise_3d_object_system(void);
extern void deinitialise_3d_object_system(void);
extern void set_rendered_textures_allowed(int environment_maps, int shadows);
extern void enable_bloom(void);
extern void disable_bloom(void);
extern void disable_3d_effects(int flags);
extern void initialise_game_memory_pools(void);
extern void *create_texture_graphic_collection(MEMORY_POOL pool, char *filename, int load_type, int usage_flags);
extern void set_texture_graphic_current_usage(int x);
extern void display_boot_screen(void *directory, char *name);
extern void wait_boot_screen(float minimum_time, float maximum_time);
extern void initialise_application_fonts(void);
extern void set_active_screen(int screen);
extern void initialise_game_systems(void);
extern void deinitialise_game_systems(void);
extern void start_gameloop(void);
extern void deinitialise_network_system(void);
extern void disable_particle_system(void);

int use_xbox_cars = 0;
int use_xbox_tracks = 0;
int use_xbox_cockpits = 0;
int use_xbox_ui = 0;
int game_finished = 0;
int sound_enabled = 1;

int application_model_detail;
int application_colour_depth;
unsigned char graphics_options;

// FUNCTION: 0x490ea0
void read_registry_settings(void)
{
	HKEY software_key;
	HKEY company_key;
	HKEY game_key;
	DWORD type;
	DWORD name_size;
	DWORD data_size;
	char name[0x40];
	BYTE data[0x200];
	char message[0x200];
	int index;
	long result;

	graphics_options = 0;
	application_colour_depth = 32;
	application_model_detail = 2;
	application_settings.network_port = 2300;
	safe_strcpy(application_settings.network_player_name, sizeof(application_settings.network_player_name), "Unnamed Player");
	application_settings.network_interface[0] = 0;

	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Software", 0, KEY_ALL_ACCESS, &software_key) != ERROR_SUCCESS)
	{
#line 119 "\fr3\source\project.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to open software registry key");
	}

	if (RegOpenKeyExA(software_key, "Empire Interactive", 0, KEY_ALL_ACCESS, &company_key))
	{
		RegCloseKey(software_key);
		return;
	}

	if (RegOpenKeyExA(company_key, "Ford Racing 3", 0, KEY_ALL_ACCESS, &game_key))
	{
		RegCloseKey(software_key);
		RegCloseKey(company_key);
		return;
	}

	index = 0;

	do
	{
		name_size = sizeof(name);
		data_size = sizeof(data);
		result = RegEnumValueA(game_key, index, name, &name_size, NULL, &type, data, &data_size);

		switch (result)
		{
			case ERROR_SUCCESS:
			{
				if (!strcmp("Display Adapter", name))
					safe_strcpy(application_settings.display_adapter_name, sizeof(application_settings.display_adapter_name), (char *)data);

				if (!strcmp("Resolution", name))
					sscanf((char *)data, "%d x %d x %d", &application_settings.width, &application_settings.height, &application_colour_depth);

				if (!strcmp("Audio Adapter", name))
					safe_strcpy(application_settings.sound_device_name, 0x100, (char *)data);

				if (!strcmp("Enable Sound", name))
					sound_enabled = *(int *)data;

				if (!strcmp("Player Name", name))
					safe_strcpy(application_settings.network_player_name, sizeof(application_settings.network_player_name), (char *)data);

				if (!strcmp("Port Number", name))
					application_settings.network_port = *(int *)data;

				if (!strcmp("Interface", name))
					safe_strcpy(application_settings.network_interface, sizeof(application_settings.network_interface), (char *)data);

				if (!strcmp("Dynamic Shadows", name))
				{
					if (*(int *)data)
						graphics_options |= GRAPHICS_OPTION_DYNAMIC_SHADOWS;
				}

				if (!strcmp("Environment Mapping", name))
				{
					if (*(int *)data)
						graphics_options |= GRAPHICS_OPTION_ENVIRONMENT_MAPPING;
				}

				if (!strcmp("Model Detail Level", name))
				{
					switch (*(int *)data)
					{
						case 0:
							application_model_detail = 0;
							break;
						case 1:
							application_model_detail = 1;
							break;
						case 2:
							application_model_detail = 2;
							break;
					}

					if (application_model_detail == 2)
					{
						use_xbox_cars = 1;
						use_xbox_tracks = 1;
						use_xbox_cockpits = 1;
						use_xbox_ui = 1;
					}
				}

				if (!strcmp("Visual Range Level", name))
				{
					switch (*(int *)data)
					{
						case 0:
							application_visual_range = 0;
							break;
						case 1:
							application_visual_range = 1;
							break;
						case 2:
							application_visual_range = 2;
							break;
					}
				}

				if (!strcmp("Depth of Field", name))
				{
					if (*(int *)data)
						graphics_options |= GRAPHICS_OPTION_DEPTH_OF_FIELD;
				}

				if (!strcmp("Heathaze", name))
				{
					if (*(int *)data)
						graphics_options |= GRAPHICS_OPTION_HEATHAZE;
				}

				if (!strcmp("Specular Bloom", name))
				{
					if (*(int *)data)
						graphics_options |= GRAPHICS_OPTION_SPECULAR_BLOOM;
				}
				break;
			}

			case ERROR_NO_MORE_ITEMS:
				break;

			default:
				FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, NULL, result, 0, message, sizeof(message), NULL);
#line 436
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to enumerate values from the registry - %s", message);
				break;
		}

		index++;
	} while (result != ERROR_NO_MORE_ITEMS);

	RegCloseKey(software_key);
	RegCloseKey(company_key);
	RegCloseKey(game_key);
}

// FUNCTION: 0x4912c0
void game_main(int argc, char **argv)
{
	int no_gpu_sync;
	float debug_distance;
	int count;

	application_settings.fullscreen = 0;
	application_settings.width = 640;
	application_settings.height = 480;
	sound_enabled = 1;
	read_registry_settings();
	movie_streaming_disabled = 0;
	music_system_active = 1;
	no_gpu_sync = 0;
	set_speech_system_active(1);

	if (argc)
	{
		for (count = 0; count < argc; count++)
		{
			if (!strnicmp("fs", argv[count], strlen("fs")))
			{
				if (!strnicmp("fs:", argv[count], strlen("fs:")))
					sscanf(argv[count], "fs:%d", &application_settings.fullscreen);
				else
					application_settings.fullscreen = 1;
			}
			else if (!strnicmp("dd:", argv[count], strlen("dd:")))
				sscanf(argv[count], "dd:%f", &debug_distance);
			else if (!strnicmp("1600", argv[count], strlen("1600")))
			{
				application_settings.width = 1600;
				application_settings.height = 1200;
			}
			else if (!strnicmp("1280", argv[count], strlen("1280")))
			{
				application_settings.width = 1280;
				application_settings.height = 1024;
			}
			else if (!strnicmp("1024", argv[count], strlen("1024")))
			{
				application_settings.width = 1024;
				application_settings.height = 768;
			}
			else if (!strnicmp("800", argv[count], strlen("800")))
			{
				application_settings.width = 800;
				application_settings.height = 600;
			}
			else if (!strnicmp("640", argv[count], strlen("640")))
			{
				application_settings.width = 640;
				application_settings.height = 480;
			}
			else if (!strnicmp("320", argv[count], strlen("320")))
			{
				application_settings.width = 320;
				application_settings.height = 240;
			}
			else if (!strnicmp("pal", argv[count], strlen("pal")))
			{
				application_settings.width = 640;
				application_settings.height = 512;
			}
			else if (!strnicmp("ntsc", argv[count], strlen("ntsc")))
			{
				application_settings.width = 640;
				application_settings.height = 448;
			}
			else if (!strnicmp("xcars", argv[count], strlen("xcars")))
				use_xbox_cars = 1;
			else if (!strnicmp("xtracks", argv[count], strlen("xtracks")))
				use_xbox_tracks = 1;
			else if (!strnicmp("xcocks", argv[count], strlen("xcocks")))
				use_xbox_cockpits = 1;
			else if (!strnicmp("xui", argv[count], strlen("xui")))
				use_xbox_ui = 1;
			else if (!strnicmp("fast", argv[count], strlen("fast")))
			{
			}
			else if (!strnicmp("nomusic", argv[count], strlen("nomusic")))
				music_system_active = 0;
			else if (!strnicmp("nostream", argv[count], strlen("nostream")))
				movie_streaming_disabled = 1;
			else if (!strnicmp("nospeech", argv[count], strlen("nospeech")))
				set_speech_system_active(0);
			else if (!strnicmp("nosound", argv[count], strlen("nosound")))
			{
				sound_enabled = 0;
				music_system_active = 0;
			}
			else if (!strnicmp("no_gpu_sync", argv[count], strlen("no_gpu_sync")))
				no_gpu_sync = 1;
			else if (!strnicmp("no_particles", argv[count], strlen("no_particles")))
				disable_particle_system();
			else if (!strnicmp("ff_scale", argv[count], strlen("ff_scale")))
				count++;
		}
	}

	application_settings.fullscreen = 1;
	initialise_debug_drawing_system();

	if (application_settings.fullscreen)
	{
		set_debug_box_mode(1);
		set_debug_overlay_mode(1);
		initialise_debug_system(1);
	}
	else
	{
		set_debug_box_mode(2);
		set_debug_overlay_mode(2);
		initialise_debug_system(1);
		suppress_debug_log_timing_info(0);
	}

	deinitialise_timer();
	seed_random_number_generator();
	initialise_game_seed();
	initialise_unread_game_seed_value();
	initialise_safe_memory_system();
	reset_file_system_cd_status();
	set_maximum_local_players(2);
	initialise_input_system(7);
	set_fpu_precision_53();
	set_fpu_control_word();
	initialise_floating_point();
	get_network_port_setting();
	set_network_default_port();
	get_network_interface_setting();
	set_network_interface_address();
	initialise_network_system(0, 0.12f);
	initialise_dirdraw(0);

	if (application_settings.fullscreen)
		set_display_resolution(application_settings.width, application_settings.height, application_colour_depth, 2);
	else
		set_display_resolution(application_settings.width, application_settings.height, application_colour_depth, 1);

	initialise_movie_system();
	set_depth_of_field_depth(50.0f);
	initialise_graphics_system();
	initialise_3d_object_system();

	if (sound_enabled)
	{
		set_sound_system_active();
		set_speech_system_active(1);
		movie_sound_enabled = 1;
	}
	else
	{
		set_sound_system_inactive();
		set_speech_system_active(0);
		movie_sound_enabled = 0;
	}

	initialise_sound_system();
	initialise_speech_system();

	{
		int shadows = graphics_options & GRAPHICS_OPTION_DYNAMIC_SHADOWS;
		int environment_maps = graphics_options & GRAPHICS_OPTION_ENVIRONMENT_MAPPING;

		set_rendered_textures_allowed(environment_maps, shadows);
	}

	if (graphics_options & GRAPHICS_OPTION_SPECULAR_BLOOM)
		enable_bloom();
	else
		disable_bloom();

	if (!(graphics_options & GRAPHICS_OPTION_DEPTH_OF_FIELD))
		disable_3d_effects(2);

	if (!(graphics_options & GRAPHICS_OPTION_HEATHAZE))
		disable_3d_effects(1);

	d3d.no_gpu_sync = no_gpu_sync;
	initialise_game_memory_pools();

	{
		void *directory = create_texture_graphic_collection(get_game_memory_pool(0x38), "graphics\\boot\\graphics", 16, 1);

		set_texture_graphic_current_usage(16);
		display_boot_screen(directory, "pclegleu");
	}
	wait_boot_screen(0.0f, 5.0f);
	play_full_movie_stream("anims\\european\\empire25", 1);
	play_full_movie_stream("anims\\european\\razor25", 1);
	play_full_movie_stream("anims\\european\\intro25", 1);
	initialise_application_fonts();
	set_active_screen(main_screen);
	initialise_commandline_parameters();
	parse_application_commandline(argc, argv);
	initialise_game_systems();
	start_gameloop();
	game_finished = 1;
	deinitialise_game_systems();
	deinitialise_network_system();
	deinitialise_3d_object_system();
	exit_application();
}

/* \modules5\sound\pc\soundsys.c: the sound system: DirectSound, the banks of samples, and the sound instances, the
   copies of samples that are played. Names are from FR2 where it has them. */

#include <math.h>
#include <string.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <files.h>
#include <asyncf.h>
#include <debug.h>
#include <dxerror.h>
#include <frametime.h>
#include <winmain.h>
#include <vector.h>
#include <dsound.h>
#include <soundsys.h>
#include <soundgrp.h>
#include <seffects.h>
#include <wavefile.h>
#include <a_stream.h>
#include <wma.h>
#include <mus.h>
#include <speech.h>

#define MAX_CHANNELS 16
#define MAX_PLAYING_INSTANCES 512
#define SPEED_OF_SOUND 340.0f

#define CLAMP(x, low, high) ((x) < (low) ? (low) : ((x) > (high) ? (high) : (x)))

#define RELEASE(object) \
	if (object) \
	{ \
		(object)->lpVtbl->Release(object); \
		object = 0; \
	}

enum SOUND_INSTANCE_STATES
{
	SOUND_INSTANCE_STARTING,
	SOUND_INSTANCE_PLAYING,
	SOUND_INSTANCE_STOPPED,
	SOUND_INSTANCE_PAUSED
};

/* Flags of play_sound_instance. */
enum SOUND_PLAY_FLAGS
{
	SOUND_PLAY_LOOPING = 1,
	SOUND_PLAY_RESTART = 2
};

/* A sample in the header of a bank file. */
typedef struct
{
	char name[SOUND_NAME_LENGTH];
	int flags;
	int file_offset;
	int file_size;
} SOUND_BANK_FILE_SAMPLE;

/* What the sound card can do. */
typedef struct
{
	DWORD min_frequency;
	DWORD max_frequency;
	int hardware_channels;
	int hardware_3d;
} SOUND_BUFFER_CAPABILITIES;


BOOL CALLBACK find_sound_device(GUID *device, LPCSTR description, LPCSTR module, LPVOID context);
void initialise_sound_system_caps(void);
void create_primary_sound_buffer(void);
void calculate_sound_instance_3d_position(SOUND_SAMPLE *instance);
void calculate_sound_instance_3d_volume_levels(SOUND_SAMPLE *instance);
void quicksort_sound_instance_list(SOUND_SAMPLE **list, int instance_count, float *sort_order);
float calculate_sound_instance_sort_order(SOUND_SAMPLE *instance);
HWND get_sound_system_window(void);

IDirectSound8 *direct_sound = 0;
IDirectSoundBuffer *primary_sound_buffer = 0;
IDirectSound3DListener8 *sound_3d_listener = 0;
MEMORY_POOL sound_system_memory_pool = NO_MEMORY_POOL;
int sound_system_active = 1;
int sound_system_initialised = 0;
int sound_bank_system_initialised = 0;
int sound_device_found = 0;
float sound_system_sfx_master_volume = 1.0f;
HWND sound_system_window = 0;

SOUND_SAMPLE *system_sound_instance_play_list[MAX_PLAYING_INSTANCES];
float system_sound_instance_play_sort_order[MAX_PLAYING_INSTANCES];
int sound_volume_table[256];
SOUND_BUFFER_CAPABILITIES sound_buffer_capabilities;
int system_sound_instance_play_count;
int sound_bank_time_stamp;
int sound_bank_max_total_sounds;

#include <appset.h>
#include <version.h>

// FUNCTION: 0x4726d0
int initialise_sound_bank_system(int max_total_sounds, int unused1, int unused2, int time_stamp)
{
	if (!sound_system_initialised)
		return 0;
	sound_bank_max_total_sounds = max_total_sounds;
	sound_bank_time_stamp = time_stamp;
	sound_bank_system_initialised = 1;
	return 1;
}

// FUNCTION: 0x472700
int initialise_sound_system(void)
{
	GUID device;
	HRESULT result;
	int loop;

	sound_system_memory_pool = create_memory_pool("Sound System");
	if (!sound_system_active)
		return 0;
	sound_device_found = 0;
	DirectSoundEnumerateA(find_sound_device, &device);
	if (sound_device_found)
		result = DirectSoundCreate8(&device, &direct_sound, 0);
	else
		result = DirectSoundCreate8(0, &direct_sound, 0);
	if (result < 0)
	{
		direct_sound = 0;
		return 0;
	}
	result = direct_sound->lpVtbl->SetCooperativeLevel(direct_sound, get_sound_system_window(), DSSCL_PRIORITY);
	if (result < 0)
	{
#line 348 "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set cooperative level (%s)", get_dx_error_name(result));
	}
	initialise_sound_system_caps();

	for (loop = 0; loop <= 255; loop++)
	{
		if (!loop)
			sound_volume_table[loop] = DSBVOLUME_MIN;
		else
		{
			double volume = log(255.0 / loop) / log(2.0) * -1000.0;

			sound_volume_table[loop] = CLAMP(volume, -10000.0, 0.0);
		}
	}

	if (sound_buffer_capabilities.hardware_3d)
	{
		create_primary_sound_buffer();
		if (primary_sound_buffer->lpVtbl->QueryInterface(primary_sound_buffer, &IID_IDirectSound3DListener8,
			(void **)&sound_3d_listener) >= 0)
		{
			sound_3d_listener->lpVtbl->SetRolloffFactor(sound_3d_listener, 0.5f, DS3D_IMMEDIATE);
			sound_3d_listener->lpVtbl->SetDopplerFactor(sound_3d_listener, 1.0f, DS3D_IMMEDIATE);
		}
		else
			sound_3d_listener = 0;
		RELEASE(primary_sound_buffer);
	}
	add_shutdown_function(deinitialise_sound_system);
	sound_system_initialised = 1;
	sound_bank_system_initialised = 1;
	initialise_audio_stream_system();
	initialise_wma_system();
	return 1;
}

// FUNCTION: 0x472940
void set_sound_system_cooperative_level(void)
{
	HRESULT result;

	if (!direct_sound)
		return;
	result = direct_sound->lpVtbl->SetCooperativeLevel(direct_sound, get_sound_system_window(), DSSCL_PRIORITY);
	if (result < 0)
	{
#line 469 "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set cooperative level (%s)", get_dx_error_name(result));
	}
}

// FUNCTION: 0x4729a0
BOOL CALLBACK find_sound_device(GUID *device, LPCSTR description, LPCSTR module, LPVOID context)
{
	if (!device || strcmp(description, application_settings.sound_device_name) != 0)
		return 1;
	memcpy(context, device, sizeof(GUID));
	sound_device_found = 1;
	return 0;
}

// FUNCTION: 0x472a00
void deinitialise_sound_system(void)
{
	destroy_all_sound_groups();
	destroy_sample_banks();
	destroy_speech_banks();
	destroy_music_banks();
	RELEASE(primary_sound_buffer);
	RELEASE(sound_3d_listener);
	RELEASE(direct_sound);
	set_sound_system_inactive();
	deinitialise_audio_stream_system();
}

// FUNCTION: 0x472a90
void reset_sound_bank_system(void)
{
	destroy_sample_banks();
	destroy_speech_banks();
	destroy_music_banks();
}

// FUNCTION: 0x472aa0
void set_sound_system_active(void)
{
	sound_system_active = 1;
}

// FUNCTION: 0x472ab0
void set_sound_system_inactive(void)
{
	sound_system_active = 0;
}

// FUNCTION: 0x472ac0
int get_sound_system_active(void)
{
	return sound_system_active;
}

// FUNCTION: 0x472ad0
int update_sound_system(void)
{
	int loop;
	SOUND_GROUP_LIST *item;
	int channels;
	HRESULT result;
	int volume;

	if (!sound_system_active)
		return 1;
	system_sound_instance_play_count = 0;
	if (sound_buffer_capabilities.hardware_3d)
		channels = sound_buffer_capabilities.hardware_channels - 4;
	else
		channels = MAX_CHANNELS;

	for (item = get_sound_system_group_list(); item; item = item->next)
	{
		SOUND_SAMPLE *instance;

		for (instance = item->group->samples; instance; instance = instance->next)
		{
			if (instance->state == SOUND_INSTANCE_PLAYING && !(instance->flags & SOUND_SAMPLE_LOOPING))
			{
				DWORD status;

				result = instance->buffer->lpVtbl->GetStatus(instance->buffer, &status);
				if (result < 0)
				{
#line 713 "\modules5\sound\pc\soundsys.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to get sound buffer status (%s)", get_dx_error_name(result));
				}
				if (!(status & DSBSTATUS_PLAYING) && !(instance->flags & SOUND_SAMPLE_LOOPING))
				{
					instance->state = SOUND_INSTANCE_STOPPED;
					continue;
				}
			}
			if (instance->state != SOUND_INSTANCE_STOPPED && instance->state != SOUND_INSTANCE_PAUSED)
			{
				int added;

				instance->output_volume = get_sound_system_sfx_master_volume() * instance->volume;
				instance->output_frequency = instance->frequency;
				instance->output_pan = instance->pan;
				if (instance->group->listener && !sound_buffer_capabilities.hardware_3d)
					calculate_sound_instance_3d_volume_levels(instance);
				added = 0;
				if (instance->output_volume > 0.0f && system_sound_instance_play_count < MAX_PLAYING_INSTANCES)
				{
					system_sound_instance_play_list[system_sound_instance_play_count] = instance;
					system_sound_instance_play_sort_order[system_sound_instance_play_count] =
						calculate_sound_instance_sort_order(instance);
					if (system_sound_instance_play_sort_order[system_sound_instance_play_count] != 0.0f)
					{
						system_sound_instance_play_count++;
						added = 1;
					}
				}
				if (!added)
				{
					stop_sound_instance(instance);
					if (instance->flags & SOUND_SAMPLE_LOOPING)
						restart_sound_instance(instance);
				}
			}
		}
	}

	quicksort_sound_instance_list(system_sound_instance_play_list, system_sound_instance_play_count,
		system_sound_instance_play_sort_order);

	for (loop = system_sound_instance_play_count - 1; loop >= 0; loop--)
	{
		if (loop < channels)
		{
			if (system_sound_instance_play_list[loop]->output_volume != system_sound_instance_play_list[loop]->current_volume)
			{
				system_sound_instance_play_list[loop]->current_volume = system_sound_instance_play_list[loop]->output_volume;
				volume = (int)(system_sound_instance_play_list[loop]->output_volume * 255.0f);
				result = system_sound_instance_play_list[loop]->buffer->lpVtbl->SetVolume(system_sound_instance_play_list[loop]->buffer, sound_volume_table[volume]);
				if (result < 0)
				{
#line 830 "\modules5\sound\pc\soundsys.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to set sound buffer volume (%s)", get_dx_error_name(result));
				}
			}
			if (system_sound_instance_play_list[loop]->output_frequency != system_sound_instance_play_list[loop]->current_frequency)
			{
				system_sound_instance_play_list[loop]->current_frequency =
					system_sound_instance_play_list[loop]->output_frequency;
				result = system_sound_instance_play_list[loop]->buffer->lpVtbl->SetFrequency(
					system_sound_instance_play_list[loop]->buffer, system_sound_instance_play_list[loop]->output_frequency);
				if (result < 0)
				{
#line 849 "\modules5\sound\pc\soundsys.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to set sound buffer frequency (%s)", get_dx_error_name(result));
				}
			}
			if (!system_sound_instance_play_list[loop]->group->listener || !sound_buffer_capabilities.hardware_3d)
			{
				if (system_sound_instance_play_list[loop]->output_pan != system_sound_instance_play_list[loop]->current_pan)
				{
					int pan;

					system_sound_instance_play_list[loop]->current_pan = system_sound_instance_play_list[loop]->output_pan;
					if (system_sound_instance_play_list[loop]->output_pan < 0.0f)
					{
						volume = (int)((1.0f + system_sound_instance_play_list[loop]->output_pan) * 255.0f);
						pan = sound_volume_table[volume];
					}
					else
					{
						volume = (int)((1.0f - system_sound_instance_play_list[loop]->output_pan) * 255.0f);
						pan = -sound_volume_table[volume];
					}
					result = system_sound_instance_play_list[loop]->buffer->lpVtbl->SetPan(
						system_sound_instance_play_list[loop]->buffer, pan);
					if (result < 0)
					{
#line 901 "\modules5\sound\pc\soundsys.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Failed to set sound buffer panning (%s)", get_dx_error_name(result));
					}
				}
			}
			if (system_sound_instance_play_list[loop]->group->listener && sound_buffer_capabilities.hardware_3d)
				calculate_sound_instance_3d_position(system_sound_instance_play_list[loop]);
			if (system_sound_instance_play_list[loop]->group->listener)
				update_sound_instance_effects(system_sound_instance_play_list[loop],
					system_sound_instance_play_list[loop]->group->listener->special_effects);
		}
		switch (system_sound_instance_play_list[loop]->state)
		{
			case SOUND_INSTANCE_STARTING:
				if (loop < channels)
				{
					system_sound_instance_play_list[loop]->state = SOUND_INSTANCE_PLAYING;
					if (system_sound_instance_play_list[loop]->flags & SOUND_SAMPLE_LOOPING)
						result = system_sound_instance_play_list[loop]->buffer->lpVtbl->Play(
							system_sound_instance_play_list[loop]->buffer, 0, 0, DSBPLAY_LOOPING);
					else
						result = system_sound_instance_play_list[loop]->buffer->lpVtbl->Play(
							system_sound_instance_play_list[loop]->buffer, 0, 0, 0);
					if (result < 0)
					{
#line 980 "\modules5\sound\pc\soundsys.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Failed to play sound buffer (%s)", get_dx_error_name(result));
					}
				}
				break;
			case SOUND_INSTANCE_PLAYING:
				if (loop >= channels)
				{
					stop_sound_instance(system_sound_instance_play_list[loop]);
					restart_sound_instance(system_sound_instance_play_list[loop]);
				}
				break;
		}
	}

	if (sound_3d_listener)
	{
		if (sound_3d_listener->lpVtbl->CommitDeferredSettings(sound_3d_listener) < 0)
		{
#line 1012 "\modules5\sound\pc\soundsys.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to commit deferred sound settings for 3d sound listener");
		}
	}
	update_music_system();
	update_speech_system();
	return 1;
}

// FUNCTION: 0x472f90
SOUND_BANK load_sound_bank_file(char *directory, char *name)
{
	char filename[512];
	MEMORY_POOL pool;
	SOUND_BANK bank;
	SOUND_BANK_FILE_SAMPLE *file_samples;
	FILE *fp;
	int *data;
	int *file;
	int size;
	unsigned int number_of_samples;
	unsigned int loop;

	if (!sound_bank_system_initialised)
		return invalid_sound_bank;
	safe_sprintf(filename, sizeof(filename), "%s\\%s.spc", directory, name);
	pool = get_temporary_memory_pool();
	size = file_size(filename);
	fp = safe_fopen(filename, "rb");
	if (!fp)
	{
#line 1098 "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to load bank file (%s)", filename);
	}
	file = safe_malloc_aligned_memory(pool, size, 0);
	safe_fread(file, size, 1, fp);
	data = file;
	number_of_samples = *data++;
	file_samples = (SOUND_BANK_FILE_SAMPLE *)data;
	bank = create_sample_bank(number_of_samples);

	for (loop = 0; loop < number_of_samples; loop++)
	{
		SOUND_SAMPLE *sample = add_sample_to_bank(bank);

		safe_strcpy(sample->name, sizeof(sample->name), file_samples->name);
		sample->file_offset = file_samples->file_offset;
		sample->file_size = file_samples->file_size;
		sample->flags = file_samples->flags;
		file_samples++;
	}

	{
		SOUND_SAMPLE *samples;
		int count;

		char *wave_data;
		unsigned int loop;

		samples = get_bank_samples(bank, &count);
		wave_data = (char *)file_samples;

		for (loop = 0; loop < (unsigned int)count; loop++)
		{
			SOUND_SAMPLE *sample = &samples[loop];

			load_sample_wave(wave_data + sample->file_offset, sample->file_size, sample);
		}
	}
	safe_free(pool, file);
	safe_fclose(fp);
	return bank;
}

// FUNCTION: 0x4730f0
SOUND_ID find_sound_sample(SOUND_BANK bank, char *name)
{
	int number_of_samples;
	unsigned int loop;
	SOUND_SAMPLE *samples;

	if (!sound_system_active || !sound_system_initialised)
		return invalid_sound_id;
	samples = get_bank_samples(bank, &number_of_samples);

	for (loop = 0; loop < (unsigned int)number_of_samples; loop++)
	{
		if (stricmp(name, samples[loop].name) == 0)
		{
			SOUND_ID id;

			id.type = bank.type;
			id.stamp = bank.stamp;
			id.bank = bank.index;
			id.index = loop;
			return id;
		}
	}

	return invalid_sound_id;
}

// FUNCTION: 0x4731e0
int get_number_of_sound_samples(SOUND_BANK bank)
{
	int number_of_samples;

	get_bank_samples(bank, &number_of_samples);
	return number_of_samples;
}

// FUNCTION: 0x473200
SOUND_SAMPLE *get_sound_sample(SOUND_BANK bank, int index)
{
	int number_of_samples;

	return &get_bank_samples(bank, &number_of_samples)[index];
}

// FUNCTION: 0x473230
SOUND_SAMPLE *create_sound_instance(MEMORY_POOL pool, SOUND_GROUP *group, SOUND_ID id)
{
	SOUND_SAMPLE *new_instance;
	SOUND_SAMPLE *sample;

	if (!sound_system_initialised)
		return 0;
	new_instance = safe_malloc_aligned_memory(pool, sizeof(SOUND_SAMPLE), 0);
	memset(new_instance, 0, sizeof(SOUND_SAMPLE));
	sample = get_sample(id);
	new_instance->buffer = clone_sound_buffer(sample->buffer);
	if (sound_buffer_capabilities.hardware_3d && sample->flags & SOUND_SAMPLE_3D)
		new_instance->buffer_3d = create_3d_sound_buffer(group, new_instance->buffer);
	new_instance->state = SOUND_INSTANCE_STOPPED;
	if (group->samples)
	{
		group->samples->prev = new_instance;
		group->samples->prev->next = group->samples;
		group->samples->prev->prev = 0;
		group->samples = new_instance;
	}
	else
	{
		group->samples = new_instance;
		group->samples->next = 0;
		group->samples->prev = 0;
	}
	new_instance->group = group;
	new_instance->data_size = sample->data_size;
	new_instance->default_frequency = sample->default_frequency;
#ifndef FR3_INT
	new_instance->frequency = sample->default_frequency;
#endif
	new_instance->flags = sample->flags;
	safe_strcpy(new_instance->name, sizeof(new_instance->name), sample->name);
	return new_instance;
}

// FUNCTION: 0x473320
void play_sound_instance(SOUND_SAMPLE *instance, int flags)
{
	if (!sound_system_active)
		return;
	if (flags & SOUND_PLAY_LOOPING)
		instance->flags |= SOUND_SAMPLE_LOOPING;
	else
		instance->flags &= ~SOUND_SAMPLE_LOOPING;
	if (flags & SOUND_PLAY_RESTART)
		stop_sound_instance(instance);
	instance->state = SOUND_INSTANCE_STARTING;
}

// FUNCTION: 0x473360
void restart_sound_instance(SOUND_SAMPLE *instance)
{
	if (!sound_system_active)
		return;
	instance->state = SOUND_INSTANCE_STARTING;
}

// FUNCTION: 0x473380
void resume_sound_instance(SOUND_SAMPLE *instance)
{
	if (!sound_system_active || instance->state != SOUND_INSTANCE_PAUSED)
		return;
	instance->state = SOUND_INSTANCE_STOPPED;
	restart_sound_instance(instance);
}

// FUNCTION: 0x4733a0
void pause_sound_instance(SOUND_SAMPLE *instance)
{
	HRESULT result;

	if (!sound_system_initialised || instance->state == SOUND_INSTANCE_STOPPED)
		return;
	result = instance->buffer->lpVtbl->Stop(instance->buffer);
	if (result < 0)
	{
#line VERSION(1585, 1584) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to stop sound buffer (%s)", get_dx_error_name(result));
	}
	instance->state = SOUND_INSTANCE_PAUSED;
}

// FUNCTION: 0x473410
void stop_sound_instance(SOUND_SAMPLE *instance)
{
	HRESULT result;

	if (!sound_system_initialised || instance->state != SOUND_INSTANCE_PLAYING)
		return;
	result = instance->buffer->lpVtbl->Stop(instance->buffer);
	if (result < 0)
	{
#line VERSION(1632, 1631) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to stop sound buffer (%s)", get_dx_error_name(result));
	}
	if (instance->buffer->lpVtbl->SetCurrentPosition(instance->buffer, 0) < 0)
	{
#line VERSION(1638, 1637) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set current sound position to the start of the buffer");
	}
	instance->state = SOUND_INSTANCE_STOPPED;
}

// FUNCTION: 0x4734b0
void destroy_sound_instance(MEMORY_POOL pool, SOUND_SAMPLE *instance)
{
	if (instance->prev)
		instance->prev->next = instance->next;
	else
	{
		if (!instance->group)
		{
#line VERSION(1671, 1670) "\modules5\sound\pc\soundsys.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Instance doesn't have a parent!");
		}
		instance->group->samples = instance->next;
	}
	if (instance->next)
		instance->next->prev = instance->prev;
	RELEASE(instance->buffer);
	RELEASE(instance->buffer_3d);
	safe_free(pool, instance);
}

// FUNCTION: 0x473570
void set_sound_instance_priority(SOUND_SAMPLE *instance, float priority)
{
	if (!direct_sound)
		return;
	instance->priority = priority;
}

// FUNCTION: 0x473590
void set_sound_instance_volume(SOUND_SAMPLE *instance, float volume)
{
	if (!direct_sound)
		return;
	instance->volume = volume;
}

// FUNCTION: 0x4735b0
float get_sound_instance_volume(SOUND_SAMPLE *instance)
{
	return instance->volume;
}

// FUNCTION: 0x4735c0
void set_sound_instance_frequency(SOUND_SAMPLE *instance, DWORD frequency)
{
	if (!direct_sound)
		return;
	instance->frequency = CLAMP(frequency, sound_buffer_capabilities.min_frequency, sound_buffer_capabilities.max_frequency);
}

// FUNCTION: 0x4735f0
void set_sound_instance_3d_position(void)
{
}

// FUNCTION: 0x473600
void set_sound_instance_pan(SOUND_SAMPLE *instance, float pan)
{
	if (!direct_sound)
		return;
	instance->pan = pan;
}

// FUNCTION: 0x473620
void set_sound_instance_user_data(SOUND_SAMPLE *instance, void *user_data)
{
	instance->user_data = user_data;
}

// FUNCTION: 0x473630
void *get_sound_instance_user_data(SOUND_SAMPLE *instance)
{
	return instance->user_data;
}

// FUNCTION: 0x473640
int get_sound_sample_field_48(SOUND_SAMPLE *instance)
{
	return instance->field_48;
}

// FUNCTION: 0x473650
int get_system_sound_sample_default_frequency(SOUND_ID id)
{
	return get_sample(id)->default_frequency;
}

// FUNCTION: 0x473660
void initialise_sound_system_caps(void)
{
	DSCAPS caps;
	IDirectSoundBuffer *buffers[MAX_CHANNELS];
	int loop;

	if (!direct_sound)
		return;
	memset(&caps, 0, sizeof(caps));
	caps.dwSize = sizeof(caps);
	if (direct_sound->lpVtbl->GetCaps(direct_sound, &caps) < 0)
	{
#line VERSION(1943, 1942) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get sound device capabilities");
	}
	sound_buffer_capabilities.min_frequency = caps.dwMinSecondarySampleRate;
	sound_buffer_capabilities.max_frequency = caps.dwMaxSecondarySampleRate;
	if (caps.dwMinSecondarySampleRate == caps.dwMaxSecondarySampleRate)
	{
		sound_buffer_capabilities.min_frequency = 8000;
		sound_buffer_capabilities.max_frequency = 48000;
	}
	sound_buffer_capabilities.hardware_channels = 0;

	do
	{
		DSBUFFERDESC desc;
		WAVEFORMATEX format;

		format.wFormatTag = WAVE_FORMAT_PCM;
		format.nChannels = 1;
		format.nSamplesPerSec = 22050;
		format.nAvgBytesPerSec = 44100;
		format.nBlockAlign = 2;
		format.wBitsPerSample = 16;
		format.cbSize = 0;
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_LOCHARDWARE;
		desc.dwBufferBytes = 4;
		desc.lpwfxFormat = &format;
		if (direct_sound->lpVtbl->CreateSoundBuffer(direct_sound, &desc, &buffers[sound_buffer_capabilities.hardware_channels], 0) < 0)
			break;
		sound_buffer_capabilities.hardware_channels++;
	} while (sound_buffer_capabilities.hardware_channels < sizeof(buffers) / sizeof(buffers[0]));

	for (loop = 0; loop < sound_buffer_capabilities.hardware_channels; loop++)
		buffers[loop]->lpVtbl->Release(buffers[loop]);

	sound_buffer_capabilities.hardware_3d = 0;
	sound_buffer_capabilities.min_frequency += (int)(sound_buffer_capabilities.min_frequency * 0.2f);
	sound_buffer_capabilities.max_frequency -= (int)(sound_buffer_capabilities.max_frequency * 0.05f);
}

// FUNCTION: 0x473860
void create_primary_sound_buffer(void)
{
	DSBUFFERDESC desc;
	WAVEFORMATEX format;
	HRESULT result;

	if (!direct_sound)
		return;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
	result = direct_sound->lpVtbl->CreateSoundBuffer(direct_sound, &desc, &primary_sound_buffer, 0);
	if (result < 0)
	{
#line VERSION(2105, 2104) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create primary sound buffer (%s)", get_dx_error_name(result));
	}
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = 2;
	format.nSamplesPerSec = 22050;
	format.nBlockAlign = 4;
	format.nAvgBytesPerSec = 88200;
	format.wBitsPerSample = 16;
	format.cbSize = 0;
	primary_sound_buffer->lpVtbl->SetFormat(primary_sound_buffer, &format);
	if (primary_sound_buffer->lpVtbl->Play(primary_sound_buffer, 0, 0, DSBPLAY_LOOPING) < 0)
	{
#line VERSION(2133, 2132) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set the primary sound buffer to looping");
	}
}

// FUNCTION: 0x473970
IDirectSoundBuffer8 *create_sound_buffer(int size, WAVEFORMATEX *format, int is_3d, int has_effects)
{
	DSBUFFERDESC desc;
	IDirectSoundBuffer *buffer;
	IDirectSoundBuffer8 *buffer8;
	HRESULT result;

	if (!direct_sound)
		return 0;
	if (is_3d && format->nChannels == 2)
	{
#line VERSION(2166, 2165) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Cannot set a stereo wave file as a 3d buffer");
	}
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_LOCDEFER | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY;
	desc.dwBufferBytes = size;
	desc.lpwfxFormat = format;
	if (has_effects)
		desc.dwFlags |= DSBCAPS_CTRLFX;
	if (is_3d && sound_buffer_capabilities.hardware_3d)
	{
		desc.dwFlags |= DSBCAPS_CTRL3D;
		desc.guid3DAlgorithm = DS3DALG_HRTF_LIGHT;
	}
	else
		desc.dwFlags |= DSBCAPS_CTRLPAN;
	result = direct_sound->lpVtbl->CreateSoundBuffer(direct_sound, &desc, &buffer, 0);
	if (result < 0)
	{
#line VERSION(2197, 2196) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create secondary sound buffer (%s)", get_dx_error_name(result));
	}
	if (buffer->lpVtbl->QueryInterface(buffer, &IID_IDirectSoundBuffer8, (void **)&buffer8) < 0)
	{
#line VERSION(2207, 2206) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get soundbuffer8 interface");
	}
	buffer->lpVtbl->Release(buffer);
	return buffer8;
}

// FUNCTION: 0x473ab0
IDirectSound3DBuffer8 *create_3d_sound_buffer(SOUND_GROUP *group, IDirectSoundBuffer8 *buffer)
{
	IDirectSound3DBuffer8 *buffer_3d;
	D3DVECTOR velocity;
	D3DVECTOR position;
	D3DVECTOR orientation;
	DS3DBUFFER parameters;
	HRESULT result;

	if (!direct_sound)
		return 0;
	result = buffer->lpVtbl->QueryInterface(buffer, &IID_IDirectSound3DBuffer8, (void **)&buffer_3d);
	if (result < 0)
	{
#line VERSION(2247, 2246) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get 3d sound buffer interface (%s)", get_dx_error_name(result));
	}
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = 0.0f;
	velocity.x = 0.0f;
	velocity.y = 0.0f;
	velocity.z = 0.0f;
	orientation.x = 0.0f;
	orientation.y = 0.0f;
	orientation.z = 1.0f;
	parameters.dwSize = sizeof(parameters);
	parameters.vPosition = position;
	parameters.vVelocity = velocity;
	parameters.dwInsideConeAngle = 360;
	parameters.dwOutsideConeAngle = 360;
	parameters.vConeOrientation = orientation;
	parameters.lConeOutsideVolume = 0;
	parameters.flMinDistance = group->volume_fade_start_distance;
	parameters.flMaxDistance = group->volume_fade_end_distance;
	parameters.dwMode = DS3DMODE_HEADRELATIVE;
	if (buffer_3d->lpVtbl->SetAllParameters(buffer_3d, &parameters, DS3D_DEFERRED) < 0)
	{
#line VERSION(2281, 2280) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set 3d sound parameters");
	}
	return buffer_3d;
}

// FUNCTION: 0x473bd0
IDirectSoundBuffer8 *clone_sound_buffer(IDirectSoundBuffer8 *buffer)
{
	DSBCAPS caps;
	WAVEFORMATEX format;
	DWORD size;
	IDirectSoundBuffer8 *new_buffer;
	void *source;
	void *destination;

	if (!direct_sound)
		return 0;
	if (buffer->lpVtbl->GetFormat(buffer, 0, 0, &size) < 0)
	{
#line VERSION(2336, 2335) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get sound buffer format while cloning");
	}
	if (buffer->lpVtbl->GetFormat(buffer, &format, size, 0) < 0)
	{
#line VERSION(2342, 2341) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get sound buffer format while cloning");
	}
	memset(&caps, 0, sizeof(caps));
	caps.dwSize = sizeof(caps);
	if (buffer->lpVtbl->GetCaps(buffer, &caps) < 0)
	{
#line VERSION(2351, 2350) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get sound buffer caps while cloning");
	}
	new_buffer = create_sound_buffer(caps.dwBufferBytes, &format, caps.dwFlags & DSBCAPS_CTRL3D,
		caps.dwFlags & DSBCAPS_CTRLFX);
	source = lock_sound_buffer(buffer);
	destination = lock_sound_buffer(new_buffer);
	memcpy(destination, source, caps.dwBufferBytes);
	unlock_sound_buffer(buffer, source, caps.dwBufferBytes);
	unlock_sound_buffer(new_buffer, destination, caps.dwBufferBytes);
	return new_buffer;
}

// FUNCTION: 0x473d30
void *lock_sound_buffer(IDirectSoundBuffer8 *buffer)
{
	DWORD size;
	void *data;
	HRESULT result;

	if (!direct_sound)
		return 0;
	result = buffer->lpVtbl->Lock(buffer, 0, 0, &data, &size, 0, 0, DSBLOCK_ENTIREBUFFER);
	if (result < 0)
	{
#line VERSION(2406, 2405) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to lock sound buffer (%s)", get_dx_error_name(result));
	}
	return data;
}

// FUNCTION: 0x473db0
void unlock_sound_buffer(IDirectSoundBuffer8 *buffer, void *data, int size)
{
	HRESULT result;

	if (!direct_sound)
		return;
	result = buffer->lpVtbl->Unlock(buffer, data, size, 0, 0);
	if (result < 0)
	{
#line VERSION(2431, 2430) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to unlock sound buffer (%s)", get_dx_error_name(result));
	}
}

// FUNCTION: 0x473e00
void calculate_sound_instance_3d_position(SOUND_SAMPLE *instance)
{
	SOUND_GROUP *group;
	SOUND_LISTENER *listener;
	VIEWPOINT *viewpoint;
	VECTOR relative_position;
	VECTOR rotated_position;
	VECTOR relative_velocity;
	D3DVECTOR position;
	VECTOR rotated_velocity;
	D3DVECTOR velocity;

	if (!direct_sound)
		return;
	group = instance->group;
	listener = group->listener;
	if (!instance->buffer_3d)
		return;
	viewpoint = &listener->viewpoint;
	relative_position.x = group->position.x - listener->viewpoint.position.x;
	relative_position.y = group->position.y - listener->viewpoint.position.y;
	relative_position.z = group->position.z - listener->viewpoint.position.z;
	relative_position.w = group->position.w - listener->viewpoint.position.w;
	multiply_3d_transpose_matrix_vector(&rotated_position, viewpoint, &relative_position);
	if (vector_xyz_magnitude(&rotated_position) > 0.5f)
	{
		position.x = rotated_position.x;
		position.y = rotated_position.y;
		position.z = rotated_position.z;
	}
	else
	{
		position.x = 0.0f;
		position.y = 0.0f;
		position.z = 0.1f;
	}
	relative_velocity.x = group->velocity.x - listener->velocity.x;
	relative_velocity.y = group->velocity.y - listener->velocity.y;
	relative_velocity.z = group->velocity.z - listener->velocity.z;
	relative_velocity.w = group->velocity.w - listener->velocity.w;
	multiply_3d_transpose_matrix_vector(&rotated_velocity, viewpoint, &relative_velocity);
	velocity.x = rotated_velocity.x;
	velocity.y = rotated_velocity.y;
	velocity.z = rotated_velocity.z;
	if (instance->buffer_3d->lpVtbl->SetPosition(instance->buffer_3d, position.x, position.y, position.z, DS3D_DEFERRED) < 0)
	{
#line VERSION(2571, 2570) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set 3d sound position");
	}
	if (instance->buffer_3d->lpVtbl->SetVelocity(instance->buffer_3d, velocity.x, velocity.y, velocity.z, DS3D_DEFERRED) < 0)
	{
#line VERSION(2577, 2576) "\modules5\sound\pc\soundsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set 3d sound velocity");
	}
}

// FUNCTION: 0x473f60
void calculate_sound_instance_3d_volume_levels(SOUND_SAMPLE *instance)
{
	float speed;
	VECTOR relative_position;
	float start;
	float end;
	float volume;
	float pan;
	SOUND_LISTENER *listener;
	VECTOR listener_position;
	VECTOR group_position;
	int frequency;

	if (instance->output_volume > 0.0f)
	{
		float doppler;
		float distance;
		float sqr_distance;
		SOUND_GROUP *group;
		group = instance->group;
		listener = group->listener;
		start = group->volume_fade_start_distance;
		end = group->volume_fade_end_distance;
		relative_position.x = group->position.x - listener->viewpoint.position.x;
		relative_position.y = group->position.y - listener->viewpoint.position.y;
		relative_position.z = group->position.z - listener->viewpoint.position.z;
		relative_position.w = group->position.w - listener->viewpoint.position.w;
		sqr_distance = vector_xyz_sqr_magnitude(&relative_position);
		if (end * end > sqr_distance)
		{
			distance = (float)sqrt(sqr_distance);
			if (distance > start)
			{
				volume = (distance - start) / (end - start);
				volume = 1.0f - volume;
				volume *= volume;
				volume = CLAMP(volume, 0.0f, 1.0f);
				instance->output_volume *= volume;
			}
			if (instance->output_volume > 0.0f)
			{
				vector_xyz_safe_normalise_given_magnitude_function(&relative_position, &relative_position, distance);
				pan = vector_xyz_dot_product_function(&relative_position, &listener->viewpoint.xv);
				instance->output_pan = CLAMP(pan, -1.0f, 1.0f);
				listener_position.x = listener->viewpoint.position.x - listener->velocity.x;
				listener_position.y = listener->viewpoint.position.y - listener->velocity.y;
				listener_position.z = listener->viewpoint.position.z - listener->velocity.z;
				listener_position.w = listener->viewpoint.position.w - listener->velocity.w;
				group_position.x = group->position.x - group->velocity.x;
				group_position.y = group->position.y - group->velocity.y;
				group_position.z = group->position.z - group->velocity.z;
				group_position.w = group->position.w - group->velocity.w;
				speed = (distance - vector_xyz_range(&group_position, &listener_position)) * 1.0f;
				doppler = (SPEED_OF_SOUND - speed) / SPEED_OF_SOUND;
				frequency = (int)(doppler * instance->output_frequency);
				instance->output_frequency = CLAMP(frequency, (int)sound_buffer_capabilities.min_frequency, (int)sound_buffer_capabilities.max_frequency);
			}
		}
		else
			instance->output_volume = 0.0f;
	}
}

// FUNCTION: 0x474180
void quicksort_sound_instance_sub_list(SOUND_SAMPLE **list, float *sort_order, int left, int right)
{
	int i = left;
	int j = right;
	float x = sort_order[(left + right) / 2];

	do
	{
		while (sort_order[i] > x && i < right)
			i++;

		while (x > sort_order[j] && j > left)
			j--;

		if (i <= j)
		{
			float y = sort_order[i];
			SOUND_SAMPLE *temp;

			sort_order[i] = sort_order[j];
			sort_order[j] = y;
			temp = list[i];
			list[i] = list[j];
			list[j] = temp;
			i++;
			j--;
		}
	} while (i <= j);

	if (left < j)
		quicksort_sound_instance_sub_list(list, sort_order, left, j);
	if (i < right)
		quicksort_sound_instance_sub_list(list, sort_order, i, right);
}

// FUNCTION: 0x474250
void quicksort_sound_instance_list(SOUND_SAMPLE **list, int instance_count, float *sort_order)
{
	if (instance_count > 1)
		quicksort_sound_instance_sub_list(list, sort_order, 0, instance_count - 1);
}

// FUNCTION: 0x474270
float calculate_sound_instance_sort_order(SOUND_SAMPLE *instance)
{
	SOUND_GROUP *group = instance->group;
	float left = instance->output_volume;
	float right = instance->output_volume;
	float scale;
	float value;

	if (sound_buffer_capabilities.hardware_3d)
	{
		if (group->listener)
		{
			VECTOR relative_position;

			relative_position.x = group->position.x - group->listener->viewpoint.position.x;
			relative_position.y = group->position.y - group->listener->viewpoint.position.y;
			relative_position.z = group->position.z - group->listener->viewpoint.position.z;
			relative_position.w = group->position.w - group->listener->viewpoint.position.w;
			scale = 1.0f - vector_xyz_magnitude(&relative_position) / group->volume_fade_end_distance;
			if (scale < 0.0f)
				scale = 0.0f;
		}
		else
			scale = 1.0f;
	}
	else
		scale = 1.0f;
	value = left + right;
	value *= instance->priority;
	value *= scale;
	return value;
}

// FUNCTION: 0x474320
void set_sound_system_sfx_master_volume(float volume)
{
	sound_system_sfx_master_volume = volume;
}

// FUNCTION: 0x474330
float get_sound_system_sfx_master_volume(void)
{
	return sound_system_sfx_master_volume;
}

// FUNCTION: 0x474340
void set_sound_system_window(HWND window)
{
	sound_system_window = window;
	set_sound_system_cooperative_level();
}

// FUNCTION: 0x474350
HWND get_sound_system_window(void)
{
	if (sound_system_window)
		return sound_system_window;
	return main_window;
}

// FUNCTION: 0x474370
void fade_out_music_and_speech(void)
{
	float old_volume = get_sound_system_music_master_volume();
	float volume = old_volume;

	while (volume > 0.0f || get_speech_playing())
	{
		volume -= frame_time;
		volume = CLAMP(volume, 0.0f, 1.0f);
		update_frame_time();
		set_sound_system_music_master_volume(volume);
		asynchronous_file_system_idle();
		update_sound_system();
		Sleep(5);
	}

	stop_music_track();
	asynchronous_file_system_idle();
	update_sound_system();
	set_sound_system_music_master_volume(old_volume);
}

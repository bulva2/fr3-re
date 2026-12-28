/* \modules5\sound\pc\a_stream.c: audio streams, WAV files streamed from disk by DirectMusic. Used for the speech. */

#include <string.h>
#include <safemem.h>
#include <files.h>
#include <debug.h>
#include <dxerror.h>
#include <winmain.h>
#include <wstring.h>
#include <mmreg.h>
#include <dmusici.h>
#include <soundsys.h>
#include <a_stream.h>

#define CHUNK_ID_FMT 0x20746d66
#define CHUNK_ID_FACT 0x74636166

#define STREAM_VOLUME_OFFSET 1000

struct AUDIO_STREAM_SEGMENT_STRUCT
{
	IDirectMusicSegment8 *segment;
	MUSIC_TIME start_point;
	struct AUDIO_STREAM_SEGMENT_STRUCT *prev;
	struct AUDIO_STREAM_SEGMENT_STRUCT *next;
};

struct AUDIO_STREAM_STRUCT
{
	IDirectMusicPerformance8 *performance;
	IDirectMusicLoader8 *loader;
	IDirectMusicSegmentState8 *segment_state;
	HANDLE event;
	AUDIO_STREAM_SEGMENT *segments;
	wchar_t filename[256];
	struct AUDIO_STREAM_STRUCT *prev;
	struct AUDIO_STREAM_STRUCT *next;
};

typedef struct
{
	DWORD id;
	DWORD size;
} CHUNK_HEADER;

typedef struct
{
	DWORD number_of_samples;
} FACT_CHUNK;

int initialise_audio_stream_performance(AUDIO_STREAM *stream);
void deinitialise_audio_stream_performance(AUDIO_STREAM *stream);
void release_audio_stream_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment);
void set_audio_stream_segment_length(char *filename, IDirectMusicSegment8 *segment, IDirectMusicPerformance8 *performance);
MUSIC_TIME get_paused_start_point(MUSIC_TIME time, MUSIC_TIME start_time, MUSIC_TIME start_point, MUSIC_TIME loop_start,
	MUSIC_TIME loop_end, MUSIC_TIME length, DWORD repeats);
void add_audio_stream_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment);

MEMORY_POOL audio_stream_memory_pool = NO_MEMORY_POOL;
AUDIO_STREAM *audio_streams = 0;
int audio_stream_system_initialised = 0;

// FUNCTION: 0x475e90
void initialise_audio_stream_system(void)
{
	audio_stream_system_initialised = 1;
	audio_stream_memory_pool = create_memory_pool("Sound Streaming System");
}

// FUNCTION: 0x475eb0
void deinitialise_audio_stream_system(void)
{
	AUDIO_STREAM *stream;
	AUDIO_STREAM *next_stream;

	if (!audio_stream_system_initialised)
		return;

	for (stream = audio_streams; stream; stream = next_stream)
	{
		AUDIO_STREAM_SEGMENT *segment;
		AUDIO_STREAM_SEGMENT *next_segment;

		next_stream = stream->next;

		for (segment = stream->segments; segment; segment = next_segment)
		{
			next_segment = segment->next;
			release_audio_stream_segment(stream, segment);
			safe_free(audio_stream_memory_pool, segment);
		}

		deinitialise_audio_stream_performance(stream);
		safe_free(audio_stream_memory_pool, stream);
	}

	audio_streams = 0;
	audio_stream_system_initialised = 0;
}

// FUNCTION: 0x475f20
AUDIO_STREAM *create_audio_stream(void)
{
	if (!audio_stream_system_initialised)
		return 0;
	if (audio_streams)
	{
		audio_streams->prev = safe_malloc_aligned_memory(audio_stream_memory_pool, sizeof(AUDIO_STREAM), 0);
		memset(audio_streams->prev, 0, sizeof(AUDIO_STREAM));
		audio_streams->prev->prev = 0;
		audio_streams->prev->next = audio_streams;
		audio_streams = audio_streams->prev;
	}
	else
	{
		audio_streams = safe_malloc_aligned_memory(audio_stream_memory_pool, sizeof(AUDIO_STREAM), 0);
		memset(audio_streams, 0, sizeof(AUDIO_STREAM));
		audio_streams->prev = 0;
		audio_streams->next = 0;
	}
	if (!initialise_audio_stream_performance(audio_streams))
		return 0;
	return audio_streams;
}

// FUNCTION: 0x475ff0
void destroy_audio_stream(void *void_stream)
{
	AUDIO_STREAM *stream;
	AUDIO_STREAM_SEGMENT *segment;
	AUDIO_STREAM_SEGMENT *next_segment;

	if (!audio_stream_system_initialised)
		return;
	stream = void_stream;

	for (segment = stream->segments; segment; segment = next_segment)
	{
		next_segment = segment->next;
		release_audio_stream_segment(void_stream, segment);
		safe_free(audio_stream_memory_pool, segment);
	}

	deinitialise_audio_stream_performance(stream);
	if (stream->prev)
		stream->prev->next = stream->next;
	else
		audio_streams = stream->next;
	if (stream->next)
		stream->next->prev = stream->prev;
	safe_free(audio_stream_memory_pool, stream);
}

// FUNCTION: 0x476080
int initialise_audio_stream_performance(AUDIO_STREAM *stream)
{
	GUID notification;

	if (!audio_stream_system_initialised)
		return 0;
	if (CoCreateInstance(&CLSID_DirectMusicPerformance, 0, CLSCTX_INPROC, &IID_IDirectMusicPerformance8,
		(void **)&stream->performance) < 0)
		return 0;
	if (stream->performance->lpVtbl->InitAudio(stream->performance, 0, 0, main_window, DMUS_APATH_DYNAMIC_STEREO, 128,
		DMUS_AUDIOF_ALL, 0) < 0)
		return 0;
	if (CoCreateInstance(&CLSID_DirectMusicLoader, 0, CLSCTX_INPROC, &IID_IDirectMusicLoader8,
		(void **)&stream->loader) < 0)
		return 0;
	notification = GUID_NOTIFICATION_SEGMENT;
	if (stream->performance->lpVtbl->AddNotificationType(stream->performance, &notification) < 0)
		return 0;
	stream->event = CreateEventA(0, FALSE, FALSE, 0);
	if (stream->performance->lpVtbl->SetNotificationHandle(stream->performance, stream->event, 0) < 0)
		return 0;
	return 1;
}

// FUNCTION: 0x476150
void deinitialise_audio_stream_performance(AUDIO_STREAM *stream)
{
	if (!audio_stream_system_initialised)
		return;
	stop_audio_stream(stream);
	if (stream->event)
	{
		CloseHandle(stream->event);
		stream->event = 0;
	}
	if (stream->loader)
	{
		stream->loader->lpVtbl->Release(stream->loader);
		stream->loader = 0;
	}
	if (stream->performance)
	{
		stream->performance->lpVtbl->CloseDown(stream->performance);
		stream->performance->lpVtbl->Release(stream->performance);
		stream->performance = 0;
	}
}

// FUNCTION: 0x4761c0
AUDIO_STREAM_SEGMENT *load_audio_stream_segment(void *void_stream, char *filename)
{
	AUDIO_STREAM *stream;
	AUDIO_STREAM_SEGMENT segment;

	if (!audio_stream_system_initialised)
		return 0;
	stream = void_stream;
	if (!file_exists(filename))
	{
#line 469 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Could not find %s", filename);
	}
	char_to_wchar(stream->filename, (unsigned char *)filename);
	if (stream->loader->lpVtbl->LoadObjectFromFile(stream->loader, &CLSID_DirectMusicSegment, &IID_IDirectMusicSegment8,
		stream->filename, (void **)&segment.segment) < 0)
		return 0;
	if (segment.segment->lpVtbl->Download(segment.segment, stream->performance) < 0)
		return 0;
	set_audio_stream_segment_length(filename, segment.segment, stream->performance);
	add_audio_stream_segment(stream, &segment);
	return stream->segments;
}

// FUNCTION: 0x476270
void release_audio_stream_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	if (!audio_stream_system_initialised || !segment->segment)
		return;
	stop_audio_stream(stream);
	if (segment->segment->lpVtbl->Unload(segment->segment, stream->performance) < 0)
		return;
	segment->segment->lpVtbl->Release(segment->segment);
}

// FUNCTION: 0x4762b0
int update_audio_stream(void *void_stream)
{
	AUDIO_STREAM *stream;
	DMUS_NOTIFICATION_PMSG *message;

	if (!audio_stream_system_initialised)
		return 0;
	if (!((AUDIO_STREAM *)void_stream)->segments)
		return 0;
	stream = void_stream;
	WaitForSingleObject(stream->event, 0);

	while (stream->performance->lpVtbl->GetNotificationPMsg(stream->performance, &message) == S_OK)
	{
		if (memcmp(&message->guidNotificationType, &GUID_NOTIFICATION_SEGMENT, sizeof(GUID)) == 0)
		{
			if (message->dwNotificationOption == DMUS_NOTIFICATION_SEGSTART)
			{
				if (stream->segment_state)
				{
					stream->segment_state->lpVtbl->Release(stream->segment_state);
					stream->segment_state = 0;
				}
				message->punkUser->lpVtbl->QueryInterface(message->punkUser, &IID_IDirectMusicSegmentState8,
					(void **)&stream->segment_state);
			}
			if (message->dwNotificationOption == DMUS_NOTIFICATION_SEGEND)
			{
				stop_audio_stream(void_stream);
				return 1;
			}
		}
		stream->performance->lpVtbl->FreePMsg(stream->performance, message);
	}

	return 0;
}

// FUNCTION: 0x476380
void play_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	if (!audio_stream_system_initialised)
		return;
	stop_audio_stream(stream);
	if (stream->performance->lpVtbl->PlaySegment(stream->performance, segment->segment, 0, 0, 0) < 0)
		return;
	segment->start_point = 0;
	segment->segment->lpVtbl->SetStartPoint(segment->segment, 0);
}

// FUNCTION: 0x4763d0
void pause_audio_stream(void *void_stream, void *void_segment)
{
	AUDIO_STREAM *stream;
	AUDIO_STREAM_SEGMENT *segment;
	HRESULT result;

	if (!audio_stream_system_initialised)
		return;
	stream = void_stream;
	segment = void_segment;
	if (!segment->segment)
		return;
	if (stream->segment_state)
	{
		MUSIC_TIME time;
		MUSIC_TIME start_time;
		MUSIC_TIME start_point;
		MUSIC_TIME loop_start;
		MUSIC_TIME loop_end;
		MUSIC_TIME length;
		DWORD repeats;

		result = stream->performance->lpVtbl->GetTime(stream->performance, 0, &time);
		if (result < 0)
		{
			segment->start_point = 0;
#line 755 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to GetTime (%s)", get_dx_error_name(result));
		}
		result = stream->segment_state->lpVtbl->GetStartTime(stream->segment_state, &start_time);
		if (result < 0)
		{
			segment->start_point = 0;
#line 762 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to GetStartTime (%s)", get_dx_error_name(result));
		}
		result = segment->segment->lpVtbl->GetStartPoint(segment->segment, &start_point);
		if (result < 0)
		{
			segment->start_point = 0;
#line 769 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to GetStartPoint (%s)", get_dx_error_name(result));
		}
		result = segment->segment->lpVtbl->GetLoopPoints(segment->segment, &loop_start, &loop_end);
		if (result < 0)
		{
			segment->start_point = 0;
#line 776 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to GetLoopPoints (%s)", get_dx_error_name(result));
		}
		result = segment->segment->lpVtbl->GetLength(segment->segment, &length);
		if (result < 0)
		{
			segment->start_point = 0;
#line 783 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to GetLength (%s)", get_dx_error_name(result));
		}
		result = segment->segment->lpVtbl->GetRepeats(segment->segment, &repeats);
		if (result < 0)
		{
			segment->start_point = 0;
#line 790 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to GetRepeats (%s)", get_dx_error_name(result));
		}
		segment->start_point = get_paused_start_point(time, start_time, start_point, loop_start, loop_end, length, repeats);
	}
	else
	{
#line 799 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to work out the offset - so music will unpause from the start of segment");
		segment->start_point = 0;
	}
	result = stream->performance->lpVtbl->StopEx(stream->performance, segment->segment, 0, DMUS_SEGF_DEFAULT);
	if (result < 0)
	{
#line 810 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to pause sound stream (%s)", get_dx_error_name(result));
	}
}

// FUNCTION: 0x476650
void resume_audio_stream(void *void_stream, void *void_segment)
{
	AUDIO_STREAM *stream;
	AUDIO_STREAM_SEGMENT *segment;
	HRESULT result;

	if (!audio_stream_system_initialised)
		return;
	stream = void_stream;
	segment = void_segment;
	if (!segment->segment)
		return;
	if (segment->segment->lpVtbl->SetStartPoint(segment->segment, segment->start_point) < 0)
	{
#line 854 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set start point to current paused position");
		if (segment->segment->lpVtbl->SetStartPoint(segment->segment, 0) < 0)
		{
#line 859 "\modules5\sound\pc\a_stream.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to set start point to zero");
		}
	}
	result = stream->performance->lpVtbl->PlaySegmentEx(stream->performance, segment->segment, 0, 0, 0, 0, 0, 0, 0);
	if (result < 0)
	{
#line 870 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to PlaySegment (%s), 2", get_dx_error_name(result));
		return;
	}
	segment->segment->lpVtbl->SetStartPoint(segment->segment, 0);
}

// FUNCTION: 0x476740
void stop_audio_stream(AUDIO_STREAM *stream)
{
	if (!audio_stream_system_initialised || !stream->segments)
		return;
	stream->performance->lpVtbl->Stop(stream->performance, 0, 0, 0, 0);
}

// FUNCTION: 0x476770
void set_audio_stream_volume(AUDIO_STREAM *stream, float volume)
{
	HRESULT result;
	LONG master_volume;

	if (!audio_stream_system_initialised)
		return;
	master_volume = sound_volume_table[(int)(volume * 255.0f)] + STREAM_VOLUME_OFFSET;
	result = stream->performance->lpVtbl->SetGlobalParam(stream->performance, &GUID_PerfMasterVolume, &master_volume,
		sizeof(master_volume));
	if (result < 0)
	{
#line 956 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to SetGlobalParam (%s)", get_dx_error_name(result));
	}
}

// FUNCTION: 0x476800
int get_audio_stream_playing(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	if (!audio_stream_system_initialised || !segment->segment)
		return 0;
	if (stream->performance->lpVtbl->IsPlaying(stream->performance, segment->segment, 0) == S_OK)
		return 1;
	return 0;
}

// FUNCTION: 0x476830
void set_audio_stream_segment_length(char *filename, IDirectMusicSegment8 *segment, IDirectMusicPerformance8 *performance)
{
	HRESULT result;
	MUSIC_TIME length;
	CHUNK_HEADER chunk;
	double tempo;
	FACT_CHUNK fact;
	int format_found = 0;
	int fact_found = 0;
	FILE *fp;
	double seconds;
	WAVEFORMATEX format;

	tempo = 120.0;
	if (!audio_stream_system_initialised)
		return;
	fp = safe_fopen(filename, "rb");
	if (!fp)
	{
#line 1066 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set the length of %s", filename);
	}
	safe_fseek(fp, 12, SEEK_SET);

	while (safe_fread(&chunk, sizeof(chunk), 1, fp) == 1)
	{
		void *data;

		if (chunk.id == CHUNK_ID_FMT)
		{
			data = safe_malloc_aligned_memory(audio_stream_memory_pool, chunk.size, 0);
			safe_fread(data, chunk.size, 1, fp);
			memcpy(&format, data, sizeof(format));
			safe_free(audio_stream_memory_pool, data);
			format_found = 1;
		}
		else if (chunk.id == CHUNK_ID_FACT)
		{
			data = safe_malloc_aligned_memory(audio_stream_memory_pool, chunk.size, 0);
			safe_fread(data, chunk.size, 1, fp);
			memcpy(&fact, data, sizeof(fact));
			safe_free(audio_stream_memory_pool, data);
			fact_found = 1;
		}
		else
			safe_fseek(fp, chunk.size, SEEK_CUR);
	}

	if (!format_found)
	{
#line 1100 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Could not find the format chunk in wav file: %s", filename);
	}
	if (!fact_found)
	{
#line 1105 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Could not find the fact chunk in wav file (all compressed wavs should have this chunk): %s", filename);
	}
	safe_fclose(fp);
	seconds = (double)fact.number_of_samples / (double)format.nSamplesPerSec;
	length = seconds * DMUS_PPQ * tempo / 60.0;
	result = segment->lpVtbl->SetLength(segment, length);
	if (result < 0)
	{
#line 1120 "\modules5\sound\pc\a_stream.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set wav length - setting to 1 (resuming a pause will restart) (%s)", get_dx_error_name(result));
		segment->lpVtbl->SetLength(segment, 1);
	}
}

// FUNCTION: 0x476a80
MUSIC_TIME get_paused_start_point(MUSIC_TIME time, MUSIC_TIME start_time, MUSIC_TIME start_point, MUSIC_TIME loop_start,
	MUSIC_TIME loop_end, MUSIC_TIME length, DWORD repeats)
{
	__int64 offset = time - (start_time - start_point);
	__int64 end64 = loop_end ? loop_end : length;
	__int64 start64 = loop_start;

	if (repeats && end64 > start64 && end64 > start_point)
	{
		__int64 limit;

		if (repeats != -1 && offset > (limit = start64 + (end64 - start64) * (int)repeats))
			offset -= (end64 - start64) * repeats;
		else if (offset > start64)
			offset = start64 + (offset - start64) % (end64 - start64);
	}
	if (offset < 0x7fffffff)
		return offset;
	return 0x7fffffff;
}

// FUNCTION: 0x476bc0
void add_audio_stream_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	AUDIO_STREAM_SEGMENT *head;

	if (!audio_stream_system_initialised)
		return;
	head = stream->segments;
	if (head)
	{
		head->prev = safe_malloc_aligned_memory(audio_stream_memory_pool, sizeof(AUDIO_STREAM_SEGMENT), 0);
		memcpy(head->prev, segment, sizeof(AUDIO_STREAM_SEGMENT));
		head->prev->prev = 0;
		head->prev->next = head;
		stream->segments = head->prev;
	}
	else
	{
		head = safe_malloc_aligned_memory(audio_stream_memory_pool, sizeof(AUDIO_STREAM_SEGMENT), 0);
		memcpy(head, segment, sizeof(AUDIO_STREAM_SEGMENT));
		head->prev = 0;
		head->next = 0;
		stream->segments = head;
	}
}

// FUNCTION: 0x476c80
void remove_audio_stream_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	if (!audio_stream_system_initialised)
		return;
	if (segment->prev)
		segment->prev->next = segment->next;
	else
		stream->segments = segment->next;
	if (segment->next)
		segment->next->prev = segment->prev;
	safe_free(audio_stream_memory_pool, segment);
}

// FUNCTION: 0x476cc0
void free_audio_stream_segments(AUDIO_STREAM *stream)
{
	AUDIO_STREAM_SEGMENT *segment;
	AUDIO_STREAM_SEGMENT *next_segment;

	for (segment = stream->segments; segment; segment = next_segment)
	{
		next_segment = segment->next;
		safe_free(audio_stream_memory_pool, segment);
	}

	stream->segments = 0;
}

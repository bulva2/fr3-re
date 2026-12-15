/* \modules5\sound\pc\a_stream.c: streams WAV files (the speech) through DirectMusic. Header name and names are ours. */
#ifndef A_STREAM_H
#define A_STREAM_H

typedef struct AUDIO_STREAM_STRUCT AUDIO_STREAM;
typedef struct AUDIO_STREAM_SEGMENT_STRUCT AUDIO_STREAM_SEGMENT;

extern void initialise_audio_stream_system(void);
extern void deinitialise_audio_stream_system(void);
extern AUDIO_STREAM *create_audio_stream(void);
extern void destroy_audio_stream(AUDIO_STREAM *stream);
extern AUDIO_STREAM_SEGMENT *load_audio_stream_segment(AUDIO_STREAM *stream, char *filename);
extern int update_audio_stream(AUDIO_STREAM *stream);
extern void play_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment);
extern void pause_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment);
extern void resume_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment);
extern void stop_audio_stream(AUDIO_STREAM *stream);
extern void set_audio_stream_volume(AUDIO_STREAM *stream, float volume);
extern int get_audio_stream_playing(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment);

#endif

/* \modules5\mpeg\pc\mpegsimp.c: movies played from disk. Header name is ours; function names from FR2. */
#ifndef MPEGSIMP_H
#define MPEGSIMP_H

extern int get_movie_streaming_in_progress(void);
extern void play_full_movie_stream(char *name, int allow_abort);
extern void set_movie_stream_callback(int (*callback)(void));

#endif

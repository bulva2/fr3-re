/* \fr3\source\misc\save.c: loading and saving the game. Header name is ours.
   load_game_data is defined void in save.c, but leaves save_game_result in EAX and ui_file.c uses it as the result. */
#ifndef SAVE_H
#define SAVE_H

extern int load_game_data(int port, int save_type, int save_index, int check_only);
extern int save_game_data(int port, int save_type, int save_index, int check_only);
extern int calculate_save_game_memory_card_blocks_required(int save_type);
extern int save_get_free_blocks(int port);
extern void set_save_game_result_ok(void);
extern void set_save_game_error(int error);

extern void initialise_save_game(void);
extern void deinitialise_save_game(void);

#endif

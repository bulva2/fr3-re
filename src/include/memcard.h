/* \modules5\system\pc\memcard.c: the PC's memory card emulation (save files on disk). Header name is ours. */
#ifndef MEMCARD_H
#define MEMCARD_H

extern int memory_card_format(int port);
extern int memory_card_check_formatted(int port);
extern int memory_card_get_free_blocks(int port);
extern int memory_card_calculate_blocks_required(int number_of_files, int *file_size_array);
extern int memory_card_file_exist(int port, const char *pathname, const char *filename);
extern int memory_card_load_data(int port, const char *pathname, const char *filename, void *buffer, int buffer_size);
extern int memory_card_save_data(int port, const char *pathname, const char *filename, void *buffer, int size);
extern void set_memory_card_icon_file_list_name(const char *name);
extern void set_memory_card_icon_file_copying_name(const char *name);
extern void set_memory_card_icon_file_deleting_name(const char *name);
extern void set_memory_card_icon_file_title(const char *title);
extern void set_memory_card_icon_file_linebreak(int linebreak);
extern int memory_card_get_file_modification_date(int port, const char *pathname, const char *filename, int *hours,
	int *minutes, int *seconds, int *day, int *month, int *year);
extern int memory_card_get_system_file_size(void);

extern void initialise_memory_card(void);
extern void memory_card_begin_batch_processing(int port);
extern void memory_card_end_batch_processing(int port);

#endif

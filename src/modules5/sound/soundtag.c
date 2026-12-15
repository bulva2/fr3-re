/* \modules5\sound\soundtag.c: reads the name of a sound ("file:bank:first:tracks"). File and names from FR2. */

#include <stdio.h>

// FUNCTION: 0x472660
int parse_sound_tag(const char *sound_tag, char *file_name_buffer, int *bank_file_index, int *banks_first_enum,
	int *num_tracks_in_bankfile)
{
	char l_file_name_buffer[512];
	int l_bank_file_index = 0;
	int l_banks_first_enum = 0;
	int l_num_tracks_in_bankfile = 0;

	file_name_buffer = !file_name_buffer ? l_file_name_buffer : file_name_buffer;
	bank_file_index = !bank_file_index ? &l_bank_file_index : bank_file_index;
	banks_first_enum = !banks_first_enum ? &l_banks_first_enum : banks_first_enum;
	num_tracks_in_bankfile = !num_tracks_in_bankfile ? &l_num_tracks_in_bankfile : num_tracks_in_bankfile;
	return sscanf(sound_tag, "%[^:]:%d:%d:%d", file_name_buffer, bank_file_index, banks_first_enum, num_tracks_in_bankfile) != EOF;
}


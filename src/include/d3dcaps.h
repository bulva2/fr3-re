/* d3dcaps.c (file name ours): the names of the display formats. Header name is ours. */
#ifndef D3DCAPS_H
#define D3DCAPS_H

typedef struct
{
	int format;
	char *name;
} FORMAT_NAME;

extern FORMAT_NAME display_format_names[];

extern void read_d3d_capabilities(void);
extern void check_d3d_formats(void);
extern int get_renderer_type(void);
extern char *get_network_player_name_setting(void);
extern int get_network_port_setting(void);
extern char *get_network_interface_setting(void);

#endif

/* \fr3\source\app3d\misc3d.c: the 3D database with the things every race needs. Header name is ours; names are from FR2 where
   it has them. */
#ifndef MISC3D_H
#define MISC3D_H

#include <obj3d.h>

extern void initialise_misc_3d_database_system(void);
extern void load_misc_3d_database(void);
extern void unload_misc_3d_database(void);
extern object_3d_id_number get_misc_3d_database_id(void);
extern object_3d_id_number get_misc_3d_shadow_texture_id(void);
extern object_3d_id_number get_misc_3d_racing_line_texture_id(void);
extern object_3d_id_number get_misc_3d_headlight_texture_id(void);
extern TEXTURE *get_misc_3d_environment_texture(void);
extern object_3d_id_number get_misc_3d_generic_car_id(void);
extern void initialise_application_track_system(void);
extern void initialise_misc_3d_icons(void);
extern TEXTURE *get_misc_3d_player_icon_texture(void);
extern TEXTURE *get_misc_3d_draft_icon_texture(void);

extern void set_application_unread_texture(TEXTURE *texture);		/* app3d.c */

#endif

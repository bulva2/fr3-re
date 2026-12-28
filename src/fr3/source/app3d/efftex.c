/* \fr3\source\app3d\efftex.c: the textures of the particles, light flares and skid marks. Original range 0x51a1a0-0x51a6bd.
   Names are from FR2 where it has them. */

#include <debug.h>
#include <obj3d.h>
#include <misc3d.h>
#include <efftex.h>

extern object_3d_id_number get_track_database_id(void);
extern TEXTURE *get_track_lights_texture(void);
extern void reset_3d_flare_textures(void);
extern void set_3d_flare_textures(int flare_type, TEXTURE *texture, TEXTURE *specular_texture);
extern void set_3d_flare_lens_texture(int reflection, TEXTURE *texture);
extern void add_texture_to_track_textures(TEXTURE *texture);
extern int add_particle_texture_slot(char *name);
extern void set_particle_texture_slot_texture(int slot, TEXTURE *texture);
extern void set_tyremark_texture(TEXTURE *texture, int tyremark_type);

int tyre_smoke_texture_slot;
int dust_texture_slot;
int boost_texture_slot;
int grass_texture_slot;
int spark_texture_slot;
int spray_texture_slot;
int exhaust_texture_slot;
int fire_texture_slot;
int stream_texture_slot;
int smoke_texture_slot;		/* not used; the name is a guess */

// FUNCTION: 0x51a1a0
void create_particle_texture_slots(void)
{
	tyre_smoke_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_TYRE_SMOKE");
	if (tyre_smoke_texture_slot < 0)
	{
#line 62 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	dust_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_DUST");
	if (dust_texture_slot < 0)
	{
#line 72 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	boost_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_BOOST");
	if (boost_texture_slot < 0)
	{
#line 82 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	grass_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_GRASS");
	if (grass_texture_slot < 0)
	{
#line 92 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	spark_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_SPARK");
	if (spark_texture_slot < 0)
	{
#line 102 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	spray_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_SPRAY");
	if (spray_texture_slot < 0)
	{
#line 112 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	exhaust_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_EXHAUST");
	if (exhaust_texture_slot < 0)
	{
#line 122 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	fire_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_FIRE");
	if (fire_texture_slot < 0)
	{
#line 132 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
	stream_texture_slot = add_particle_texture_slot("TEXTURE_SLOT_STREAM");
	if (stream_texture_slot < 0)
	{
#line 142 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to create particle texture slot");
	}
}

// FUNCTION: 0x51a3b0
void register_particle_flare_and_skid_textures(void)
{
	object_3d_id_number track_id = get_track_database_id();
	object_3d_id_number misc_id = get_misc_3d_database_id();
	TEXTURE *smoke_and_dust_texture = get_object_3d_texture_from_name(track_id, "SMOKEANDDUST");
	TEXTURE *texture;

	if (!smoke_and_dust_texture)
	{
#line 183 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find texture called 'SMOKEANDDUST' in track");
	}
	texture = get_object_3d_texture_from_name(track_id, "TYRE_SKID");
	if (!texture)
		texture = smoke_and_dust_texture;
	set_tyremark_texture(texture, 1);
	add_texture_to_track_textures(texture);
	texture = get_object_3d_texture_from_name(track_id, "TYRE_DENT");
	if (!texture)
		texture = smoke_and_dust_texture;
	set_tyremark_texture(texture, 2);
	add_texture_to_track_textures(texture);
	reset_3d_flare_textures();
	texture = get_object_3d_texture_from_name(track_id, "SUN_FLARE");
	set_3d_flare_textures(0, texture, get_object_3d_texture_from_name(track_id, "SPECULAR_SPRITE"));
	texture = get_object_3d_texture_from_name(track_id, "CAMERA_FLARE");
	set_3d_flare_textures(1, texture, texture);
	texture = get_object_3d_texture_from_name(track_id, "HEADLIGHT_FLARE");
	set_3d_flare_textures(2, texture, texture);
	texture = get_object_3d_texture_from_name(track_id, "REARLIGHT_FLARE");
	set_3d_flare_textures(3, texture, texture);
	texture = get_object_3d_texture_from_name(track_id, "CAMERA_FLARE");
	set_3d_flare_textures(4, texture, texture);
	set_3d_flare_lens_texture(0, get_object_3d_texture_from_name(track_id, "LENSE_REFLECTION"));
	set_3d_flare_lens_texture(1, get_object_3d_texture_from_name(track_id, "LENSE_REFLECTION2"));
	set_3d_flare_textures(1, get_track_lights_texture(), 0);
	set_particle_texture_slot_texture(dust_texture_slot, smoke_and_dust_texture);
	texture = get_object_3d_texture_from_name(misc_id, "TYRE");
	if (texture)
		set_particle_texture_slot_texture(tyre_smoke_texture_slot, texture);
	else
		set_particle_texture_slot_texture(tyre_smoke_texture_slot, smoke_and_dust_texture);
	texture = get_object_3d_texture_from_name(misc_id, "EXHAUST");
	if (texture)
		set_particle_texture_slot_texture(exhaust_texture_slot, texture);
	else
		set_particle_texture_slot_texture(exhaust_texture_slot, smoke_and_dust_texture);
	texture = get_object_3d_texture_from_name(misc_id, "BOOST");
	if (!texture)
	{
#line 319 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find boost texture");
	}
	set_particle_texture_slot_texture(boost_texture_slot, texture);
	texture = get_object_3d_texture_from_name(track_id, "GRASS");
	if (!texture)
	{
#line 331 "\fr3\source\app3d\efftex.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find grass texture");
	}
	set_particle_texture_slot_texture(grass_texture_slot, texture);
	set_particle_texture_slot_texture(spark_texture_slot, get_object_3d_texture_from_name(track_id, "SPARK"));
	texture = get_object_3d_texture_from_name(track_id, "SPRAY");
	if (texture)
		set_particle_texture_slot_texture(spray_texture_slot, texture);
	else
		set_particle_texture_slot_texture(spray_texture_slot, smoke_and_dust_texture);
	texture = get_object_3d_texture_from_name(track_id, "FIRE");
	if (texture)
		set_particle_texture_slot_texture(fire_texture_slot, texture);
	else
		set_particle_texture_slot_texture(fire_texture_slot, smoke_and_dust_texture);
	texture = get_object_3d_texture_from_name(track_id, "STREAM");
	if (texture)
		set_particle_texture_slot_texture(stream_texture_slot, texture);
	else
		set_particle_texture_slot_texture(stream_texture_slot, smoke_and_dust_texture);
}

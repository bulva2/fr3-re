/* \fr3\source\app3d\efftex.c: the textures of the particles, light flares and skid marks. Header name is ours. */
#ifndef EFFTEX_H
#define EFFTEX_H

extern int tyre_smoke_texture_slot;
extern int dust_texture_slot;
extern int boost_texture_slot;
extern int grass_texture_slot;
extern int spark_texture_slot;
extern int spray_texture_slot;
extern int exhaust_texture_slot;
extern int fire_texture_slot;
extern int stream_texture_slot;

extern void create_particle_texture_slots(void);
extern void register_particle_flare_and_skid_textures(void);

#endif

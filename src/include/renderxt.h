/* What is drawn beside the scene: the horizon, the lights along the track, the mouse pointer and the particles. Header name is ours. */
#ifndef RENDERXT_H
#define RENDERXT_H

extern void initialise_particle_renderer(void);
extern void deinitialise_particle_renderer(void);
extern void draw_particles(int flags);
extern void initialise_debug_3d_database_system(void);
extern void draw_frame_buffer_animation(void);
extern void draw_mouse_pointer_graphic(float screen_x, float screen_y);
extern void initialise_3d_system(void);
extern void draw_3d_horizon_object(int object);
extern void initialise_particle_pool(void);
extern void reset_unused_draw_settings(void);

#endif

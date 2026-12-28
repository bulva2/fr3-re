/* boosteff.c: the full-screen effect of the boost ("3D Boost Effect"): rays that move out from the centre of the viewport and show a
   small copy of the screen. Header name is ours. */
#ifndef BOOSTEFF_H
#define BOOSTEFF_H

extern void initialise_boost_effect(void);
extern void draw_boost_effect(float time, float strength);
extern void update_boost_effect_screen(void);
extern void stop_boost_effect(void);

#endif

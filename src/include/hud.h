/* \fr3\source\overlay\hud.c: the pictures, dials and texts over the race. Header name is ours. The names that begin with hud_draw_ are the
   original's (from its error messages) or follow them, the names for times and speeds are FR2's, the others are ours. */
#ifndef HUD_H
#define HUD_H

#include <stddef.h>
#include <entity.h>
#include <rgb.h>

typedef enum
{
	HUD_JUSTIFICATION_INVALID,
	HUD_JUSTIFICATION_BOTTOM_CENTRE,
	HUD_JUSTIFICATION_BOTTOM_LEFT,
	HUD_JUSTIFICATION_BOTTOM_RIGHT,
	HUD_JUSTIFICATION_CENTRE,
	HUD_JUSTIFICATION_CENTRE_LEFT,
	HUD_JUSTIFICATION_CENTRE_RIGHT,
	HUD_JUSTIFICATION_TOP_CENTRE,
	HUD_JUSTIFICATION_TOP_LEFT,
	HUD_JUSTIFICATION_TOP_RIGHT,
	HUD_JUSTIFICATION_TOP_LEFT_MIRRORED,
	HUD_JUSTIFICATION_TOP_RIGHT_MIRRORED
} HUD_JUSTIFICATION_TYPES;

#define HUD_SCALE_X 1
#define HUD_SCALE_Y 2

/* the virtual size is in units of a screen of 640 by 480 */
typedef struct
{
	void *graphic;
	float width;
	float height;
	float half_width;
	float half_height;
	float virtual_width;
	float virtual_height;
} HUD_GRAPHIC;

/* the sizes a picture or text starts with and how much they change during its time */
typedef struct
{
	int flags;
	float y;
	float y_change;
	float x;
	float x_change;
} HUD_SCALE;

typedef struct
{
	int font;
	int render_mode;
	int unread_8;
	int unread_c;
	wchar_t text[64];
} HUD_TEXT;

/* a picture or a text that stays for some time; more can follow it (add_next_hud_item) */
typedef struct HUD_ITEM_STRUCT
{
	int always_speak;
	unsigned char is_text;
	unsigned char has_background;
	unsigned char is_graphic;
	unsigned char fade_in;
	unsigned char fade_out;
	unsigned char scaling;
	unsigned char moving;
	unsigned char flashing;
	unsigned char rotating;
	unsigned char widescreen;
	unsigned char draw_always;
	float x;
	float y;
	float time;
	float time_length;
	float x_offset;
	float y_offset;
	float angle;
	float angle_change;
	HUD_SCALE *scale;
	HUD_TEXT *text;
	int sound_effect;
	int speech;
	int justification;
	RGB_COLOUR colour;
	RGB_COLOUR flash_colour1;
	RGB_COLOUR flash_colour2;
	HUD_GRAPHIC *graphic;
	struct HUD_ITEM_STRUCT *succ;
	struct HUD_ITEM_STRUCT *next_item;
	void (*finished_function)(void);
} HUD_ITEM;

/* a text for one frame */
typedef struct
{
	int numerals;							/* drawn with the pictures of the numbers */
	int font;
	int render_mode;
	float x;
	float y;
	wchar_t text[64];
	RGB_COLOUR colour;
	int justification;
} HUD_TEXT_ITEM;

/* as in hudpos.c */
typedef struct
{
	float position_panel_x;
	float position_panel_y;
	float position_label_x;
	float position_label_y;
	float position_x;
	float position_y;
	float lap_panel_x;
	float lap_panel_y;
	float lap_label_x;
	float lap_label_y;
	float lap_x;
	float lap_y;
	float time_remaining_panel_x;
	float time_remaining_panel_y;
	float time_remaining_label_x;
	float time_remaining_label_y;
	float time_remaining_x;
	float time_remaining_y;
	float lap_time_panel_x;
	float lap_time_panel_y[3];
	float lap_time_x;
	float lap_time_y[3];
	float boosts_panel_x;
	float boosts_panel_y;
	float boost_bar_x;
	float boost_bar_y;
	float boosts_y;
	float boosts_label_x;
	float boosts_label_y;
	float drafting_panel_x;
	float drafting_panel_y;
	float drafting_bar_x;
	float drafting_bar_y;
	float cars_left_panel_x;
	float cars_left_panel_y;
	float cars_left_x;
	float cars_left_y;
	float message_x;
	float message_panel_y;
	float message_y;
	float gear_x;
	float gear_y;
	float speed_x;
	float speed_y;
	float dial_x;
	float dial_y;
	float needle_x;
	float needle_y;
	float target_time_panel_x;
	float target_time_panel_y;
	float target_time_label_x;
	float target_time_label_y;
	float target_time_x;
	float target_time_y;
	float wrong_way_x;
	float wrong_way_y;
	float target_car_panel_x;
	float target_car_panel_y;
	float target_car_x;
	float target_car_y;
	float small_position_panel_x;
	float small_position_y;
	float small_position_x;
	float drift_x;
	float drift_y;
	float air_x;
	float air_y;
	float wheel_spin_x;
	float wheel_spin_y;
} HUD_LAYOUT;

extern void initialise_hud_layouts(void);
extern HUD_LAYOUT *get_hud_layout(int split_screen, int vertical_split, int player);

extern void initialise_hud_system(void);
extern void deinitialise_hud_system(void);
extern void initialise_hud(void);
extern void reset_hud(void);
extern void deinitialise_hud(void);
extern void update_hud(void);
extern void draw_hud(void);
extern void draw_paused_hud(void);
extern int create_hud_graphic_from_ui(HUD_GRAPHIC *graphic, char *filename);
extern void add_hud_text_item(float x, float y, wchar_t *text, RGB_COLOUR *colour, int font, int render_mode, int justification, int numerals);
extern HUD_ITEM *add_hud_text(float x, float y, wchar_t *text, int font, RGB_COLOUR colour, int justification, float time);
extern HUD_ITEM *add_hud_graphic(float x, float y, HUD_GRAPHIC *graphic, RGB_COLOUR colour, int justification, float time);
extern HUD_ITEM *add_next_hud_item(HUD_ITEM *item, float time);
extern void set_hud_item_position(HUD_ITEM *item, float x, float y);
extern void set_hud_item_sound_effect(HUD_ITEM *item, int sound_effect);
extern void set_hud_item_speech(HUD_ITEM *item, int speech, int always);
extern void set_hud_item_finished_function(HUD_ITEM *item, void (*function)(void));
extern void set_hud_item_start_offset(HUD_ITEM *item, float x, float y);
extern void set_hud_item_movement(HUD_ITEM *item, float x, float y);
extern void set_hud_item_fade(HUD_ITEM *item, int fade_in, int fade_out);
extern void set_hud_item_flash_colours(HUD_ITEM *item, RGB_COLOUR colour1, RGB_COLOUR colour2);
extern void set_hud_item_scale(HUD_ITEM *item, int flags, float scale, float change);
extern void set_hud_item_rotation(HUD_ITEM *item, float angle, float change);
extern void set_hud_item_widescreen(HUD_ITEM *item, int widescreen);
extern void set_hud_item_render_mode(HUD_ITEM *item, int render_mode);
extern void set_hud_item_draw_always(HUD_ITEM *item, int draw_always);
extern void set_hud_item_background(HUD_ITEM *item, int has_background);
extern void set_show_hud_flag(int show);
extern int get_show_hud_flag(void);
extern void set_show_hud_player_flag(int player, int show);
extern void set_current_hud_layout(int player);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int player));
extern void set_hud_rear_view_mirror_state(int mirror_enabled);
extern void set_hud_speed_units(int speed_units);
extern float get_hud_x_scale(void);
extern float get_hud_y_scale(void);
extern int get_hud_widescreen_flag(void);
extern void set_hud_super_start_text(int player, int text);
extern HUD_GRAPHIC *get_hud_boost_bit_graphic(void);
extern HUD_GRAPHIC *get_hud_lap_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_start_graphics(void);
extern HUD_GRAPHIC *get_hud_clip_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_time_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_boost_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_boost_panel2_graphic(void);
extern HUD_GRAPHIC *get_hud_bonus_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_timer_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_target_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_power_over_graphic(void);
extern HUD_GRAPHIC *get_hud_position_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_colour_panel_graphic(void);
extern HUD_GRAPHIC *get_hud_bonus_graphic(int type);
extern void increment_array_index_circular(int num_items, int *index);
extern void get_formatted_time_from_float_seconds(float time, wchar_t *buffer);
extern void get_time_components_from_float_seconds(float time, int *result_minutes, int *result_seconds, int *result_ms);
extern void hud_draw_formatted_texture_graphic(float x, float y, float angle, int scale_flags, float x_scale, float y_scale, int justification,
	HUD_GRAPHIC *graphic, RGB_COLOUR *colour, int widescreen);
extern void hud_draw_power_bar(float x, float y, float power, int justification, RGB_COLOUR colour, HUD_GRAPHIC *graphics, int index);
extern void hud_draw_filled_graphic(float x, float y, float value, HUD_GRAPHIC *empty_graphic, HUD_GRAPHIC *full_graphic);
extern void hud_draw_box(float x, float y, float height, float width, int justification);
extern void set_hud_item_graphic(HUD_ITEM *item, HUD_GRAPHIC *graphic);

#endif

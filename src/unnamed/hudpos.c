/* The positions of the overlay's texts and pictures for every kind of split screen. File name and names are ours. */

#include <string.h>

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

HUD_LAYOUT hud_layouts[2][2][2];

void copy_hud_layout(HUD_LAYOUT *destination, HUD_LAYOUT *source);
HUD_LAYOUT *get_hud_layout(int split_screen, int vertical_split, int player);

// FUNCTION: 0x52a650
void initialise_hud_layouts(void)
{
	HUD_LAYOUT *layout;
	HUD_LAYOUT *source;

	memset(hud_layouts, 0, sizeof(hud_layouts));

	layout = get_hud_layout(0, 0, 0);
	layout->position_panel_x = 0.0f;
	layout->position_panel_y = 36.0f;
	layout->position_label_x = 166.0f;
	layout->position_label_y = 39.0f;
	layout->position_x = 160.0f;
	layout->position_y = 58.0f;
	layout->lap_panel_x = 640.0f;
	layout->lap_panel_y = 36.0f;
	layout->lap_label_x = 473.0f;
	layout->lap_label_y = 39.0f;
	layout->lap_x = 470.0f;
	layout->lap_y = 58.0f;
	layout->time_remaining_panel_x = 640.0f;
	layout->time_remaining_panel_y = 36.0f;
	layout->time_remaining_label_x = 470.0f;
	layout->time_remaining_label_y = 39.0f;
	layout->time_remaining_x = 470.0f;
	layout->time_remaining_y = 58.0f;
	layout->lap_time_panel_x = 640.0f;
	layout->lap_time_panel_y[0] = 91.0f;
	layout->lap_time_panel_y[1] = 108.0f;
	layout->lap_time_panel_y[2] = 125.0f;
	layout->lap_time_x = 604.0f;
	layout->lap_time_y[0] = 91.0f;
	layout->lap_time_y[1] = 108.0f;
	layout->lap_time_y[2] = 125.0f;
	layout->boosts_panel_x = 0.0f;
	layout->boosts_panel_y = 91.0f;
	layout->boost_bar_x = 38.0f;
	layout->boost_bar_y = 96.0f;
	layout->boosts_y = 120.0f;
	layout->boosts_label_x = 37.0f;
	layout->boosts_label_y = 142.0f;
	layout->drafting_panel_x = 0.0f;
	layout->drafting_panel_y = 125.0f;
	layout->drafting_bar_x = 37.0f;
	layout->drafting_bar_y = 128.0f;
	layout->cars_left_panel_x = 0.0f;
	layout->cars_left_panel_y = 108.0f;
	layout->cars_left_x = 36.0f;
	layout->cars_left_y = 108.0f;
	layout->message_x = 320.0f;
	layout->message_panel_y = 120.0f;
	layout->message_y = 122.0f;
	layout->target_time_panel_x = 0.0f;
	layout->target_time_panel_y = 36.0f;
	layout->target_time_label_x = 170.0f;
	layout->target_time_label_y = 39.0f;
	layout->target_time_x = 165.0f;
	layout->target_time_y = 58.0f;
	layout->wrong_way_x = 320.0f;
	layout->wrong_way_y = 160.0f;
	layout->target_car_panel_x = 0.0f;
	layout->target_car_panel_y = 91.0f;
	layout->target_car_x = 36.0f;
	layout->target_car_y = 91.0f;
	layout->small_position_panel_x = 0.0f;
	layout->small_position_y = 108.0f;
	layout->small_position_x = 36.0f;
	layout->drift_x = 480.0f;
	layout->drift_y = 156.0f;
	layout->air_x = 480.0f;
	layout->air_y = 185.0f;
	layout->wheel_spin_x = 480.0f;
	layout->wheel_spin_y = 214.0f;

	layout = get_hud_layout(0, 1, 0);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->position_label_x = 125.0f;
	layout->position_x = 120.0f;
	layout->lap_label_x = 515.0f;
	layout->lap_x = 515.0f;
	layout->time_remaining_label_x = 513.0f;
	layout->time_remaining_x = 513.0f;
	layout->boost_bar_x = 36.0f;
	layout->target_time_label_x = 125.0f;
	layout->target_time_x = 125.0f;

	layout = get_hud_layout(1, 0, 0);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->gear_x = 595.0f;
	layout->gear_y = 204.0f;
	layout->speed_x = 581.0f;
	layout->speed_y = 222.0f;
	layout->dial_x = 679.0f;
	layout->dial_y = 286.0f;
	layout->needle_x = 603.0f;
	layout->needle_y = 324.0f;
	layout->wrong_way_y = 120.0f;

	layout = get_hud_layout(1, 0, 1);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->position_panel_y += 204.0f;
	layout->position_label_y += 204.0f;
	layout->position_y += 204.0f;
	layout->lap_panel_y += 204.0f;
	layout->lap_label_y += 204.0f;
	layout->lap_y += 204.0f;
	layout->boosts_panel_y = 295.0f;
	layout->message_panel_y += 204.0f;
	layout->message_y += 204.0f;
	layout->gear_x = 595.0f;
	layout->lap_time_panel_y[0] += 204.0f;
	layout->lap_time_panel_y[1] += 204.0f;
	layout->gear_y = 416.0f;
	layout->lap_time_panel_y[2] += 204.0f;
	layout->lap_time_y[0] += 204.0f;
	layout->speed_x = 581.0f;
	layout->lap_time_y[1] += 204.0f;
	layout->lap_time_y[2] += 204.0f;
	layout->speed_y = 434.0f;
	layout->boost_bar_y += 204.0f;
	layout->boosts_y += 204.0f;
	layout->dial_x = 679.0f;
	layout->boosts_label_y += 204.0f;
	layout->drafting_panel_y += 204.0f;
	layout->dial_y = 490.0f;
	layout->drafting_bar_y += 204.0f;
	layout->cars_left_panel_y += 204.0f;
	layout->needle_x = 603.0f;
	layout->cars_left_y += 204.0f;
	layout->target_car_panel_y += 204.0f;
	layout->needle_y = 528.0f;
	layout->target_car_y += 204.0f;
	layout->small_position_y += 204.0f;
	layout->wrong_way_x = 320.0f;
	layout->wrong_way_y = 360.0f;

	layout = get_hud_layout(1, 1, 0);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->position_label_x = 125.0f;
	layout->position_x = 120.0f;
	layout->lap_panel_x = 320.0f;
	layout->lap_label_x = 195.0f;
	layout->lap_x = 195.0f;
	layout->time_remaining_label_x = 293.0f;
	layout->time_remaining_x = 293.0f;
	layout->message_x = 160.0f;
	layout->lap_time_panel_x = 320.0f;
	layout->lap_time_x = 284.0f;
	layout->boost_bar_x = 36.0f;
	layout->gear_x = 275.0f;
	layout->gear_y = 416.0f;
	layout->speed_x = 265.0f;
	layout->speed_y = 434.0f;
	layout->dial_x = 334.0f;
	layout->dial_y = 490.0f;
	layout->needle_x = 277.0f;
	layout->needle_y = 529.0f;
	layout->message_panel_y += 50.0f;
	layout->message_y += 50.0f;
	layout->target_time_label_x = 130.0f;
	layout->target_time_x = 125.0f;
	layout->wrong_way_x = 160.0f;

	layout = get_hud_layout(1, 1, 1);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->position_panel_x = 320.0f;
	layout->position_label_x = 445.0f;
	layout->position_x = 440.0f;
	layout->lap_label_x = 515.0f;
	layout->lap_x = 515.0f;
	layout->message_x = 480.0f;
	layout->boosts_panel_x = 320.0f;
	layout->boost_bar_x = 356.0f;
	layout->boosts_label_x = 357.0f;
	layout->gear_x = 595.0f;
	layout->gear_y = 416.0f;
	layout->speed_x = 585.0f;
	layout->speed_y = 434.0f;
	layout->dial_x = 654.0f;
	layout->dial_y = 490.0f;
	layout->needle_x = 597.0f;
	layout->needle_y = 529.0f;
	layout->drafting_panel_x = 320.0f;
	layout->drafting_bar_x = 357.0f;
	layout->cars_left_panel_x = 320.0f;
	layout->cars_left_x = 356.0f;
	layout->wrong_way_x = 480.0f;
	layout->target_car_panel_x = 320.0f;
	layout->target_car_x = 356.0f;
	layout->small_position_panel_x = 320.0f;
	layout->message_panel_y += 50.0f;
	layout->message_y += 50.0f;
	layout->small_position_x = 356.0f;
}

// FUNCTION: 0x52ae10
void deinitialise_hud_layouts(void)
{
}

// FUNCTION: 0x52ae20
void copy_hud_layout(HUD_LAYOUT *destination, HUD_LAYOUT *source)
{
	memcpy(destination, source, sizeof(HUD_LAYOUT));
}

// FUNCTION: 0x52ae40
HUD_LAYOUT *get_hud_layout(int split_screen, int vertical_split, int player)
{
	return &hud_layouts[split_screen][vertical_split][player];
}

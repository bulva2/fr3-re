/* ui_draw/uicolour.c: the colours of the UI. Names are FR2's. */
#ifndef UICOLOUR_H
#define UICOLOUR_H

#include <rgb.h>

extern RGB_COLOUR ui_colour_white;
extern RGB_COLOUR ui_colour_light_grey;
extern RGB_COLOUR ui_colour_grey;
extern RGB_COLOUR ui_colour_dark_grey;
extern RGB_COLOUR ui_colour_black;
extern RGB_COLOUR ui_colour_light_red;
extern RGB_COLOUR ui_colour_red;
extern RGB_COLOUR ui_colour_dark_red;
extern RGB_COLOUR ui_colour_orange;
extern RGB_COLOUR ui_colour_yellow;
extern RGB_COLOUR ui_colour_light_green;
extern RGB_COLOUR ui_colour_green;
extern RGB_COLOUR ui_colour_dark_green;
extern RGB_COLOUR ui_colour_cyan;
extern RGB_COLOUR ui_colour_light_blue;
extern RGB_COLOUR ui_colour_blue;
extern RGB_COLOUR ui_colour_dark_blue;
extern RGB_COLOUR ui_colour_purple;
extern RGB_COLOUR ui_colour_ui_orange;
extern RGB_COLOUR default_unselected_text_colour;
extern RGB_COLOUR default_selected_text_colour;
extern RGB_COLOUR ui_button_up_background;
extern RGB_COLOUR ui_button_up_light_edge;
extern RGB_COLOUR ui_button_up_dark_edge;
extern RGB_COLOUR ui_button_highlighted_background;
extern RGB_COLOUR ui_button_highlighted_light_edge;
extern RGB_COLOUR ui_button_highlighted_dark_edge;
extern RGB_COLOUR ui_button_down_background;
extern RGB_COLOUR ui_button_down_dark_edge;
extern RGB_COLOUR ui_button_down_light_edge;
extern RGB_COLOUR ui_area_background;
extern RGB_COLOUR ui_area_light_edge;
extern RGB_COLOUR ui_area_dark_edge;
extern RGB_COLOUR ui_area_highlighted_background;
extern RGB_COLOUR ui_area_highlighted_light_edge;
extern RGB_COLOUR ui_area_highlighted_dark_edge;
extern RGB_COLOUR ui_hilight_colour;
extern RGB_COLOUR ui_ingame_title_text_colour;
extern RGB_COLOUR ui_ingame_live_text_colour;
extern RGB_COLOUR ui_ingame_dead_text_colour;
extern RGB_COLOUR ui_ingame_highlight_text_colour;
extern RGB_COLOUR ui_ingame_selected_text_colour;
extern RGB_COLOUR ui_ingame_cycle_text_colour;
extern RGB_COLOUR ui_init_screen_text_colour;
extern RGB_COLOUR ui_screen_title_text_colour;
extern RGB_COLOUR ui_option_title_text_colour;
extern RGB_COLOUR ui_list_text_default_colour;
extern RGB_COLOUR ui_list_text_hilite_colour;
extern RGB_COLOUR ui_list_text_selected_colour;
extern RGB_COLOUR ui_option_text_default_colour;
extern RGB_COLOUR ui_option_text_hilite_colour;
extern RGB_COLOUR ui_option_text_selected_colour;

extern void initialise_ui_colours(void);

#endif

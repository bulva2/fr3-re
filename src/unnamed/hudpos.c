/* The positions of the overlay's texts and pictures for every kind of split screen. File name and names are ours. */

#include <string.h>

typedef struct
{
	float x_0;
	float y_4;
	float x_8;
	float y_c;
	float x_10;
	float y_14;
	float x_18;
	float y_1c;
	float x_20;
	float y_24;
	float x_28;
	float y_2c;
	float x_30;
	float y_34;
	float x_38;
	float y_3c;
	float x_40;
	float y_44;
	float x_48;
	float y_4c;
	float y_50;
	float y_54;
	float x_58;
	float y_5c;
	float y_60;
	float y_64;
	float x_68;
	float y_6c;
	float x_70;
	float y_74;
	float y_78;
	float x_7c;
	float y_80;
	float x_84;
	float y_88;
	float x_8c;
	float y_90;
	float x_94;
	float y_98;
	float x_9c;
	float y_a0;
	float x_a4;
	float y_a8;
	float y_ac;
	float x_b0;
	float y_b4;
	float x_b8;
	float y_bc;
	float x_c0;
	float y_c4;
	float x_c8;
	float y_cc;
	float x_d0;
	float y_d4;
	float x_d8;
	float y_dc;
	float x_e0;
	float y_e4;
	float x_e8;
	float y_ec;
	float x_f0;
	float y_f4;
	float x_f8;
	float y_fc;
	float x_100;
	float y_104;
	float x_108;
	float x_10c;
	float y_110;
	float x_114;
	float y_118;
	float x_11c;
	float y_120;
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
	layout->x_0 = 0.0f;
	layout->y_4 = 36.0f;
	layout->x_8 = 166.0f;
	layout->y_c = 39.0f;
	layout->x_10 = 160.0f;
	layout->y_14 = 58.0f;
	layout->x_18 = 640.0f;
	layout->y_1c = 36.0f;
	layout->x_20 = 473.0f;
	layout->y_24 = 39.0f;
	layout->x_28 = 470.0f;
	layout->y_2c = 58.0f;
	layout->x_30 = 640.0f;
	layout->y_34 = 36.0f;
	layout->x_38 = 470.0f;
	layout->y_3c = 39.0f;
	layout->x_40 = 470.0f;
	layout->y_44 = 58.0f;
	layout->x_48 = 640.0f;
	layout->y_4c = 91.0f;
	layout->y_50 = 108.0f;
	layout->y_54 = 125.0f;
	layout->x_58 = 604.0f;
	layout->y_5c = 91.0f;
	layout->y_60 = 108.0f;
	layout->y_64 = 125.0f;
	layout->x_68 = 0.0f;
	layout->y_6c = 91.0f;
	layout->x_70 = 38.0f;
	layout->y_74 = 96.0f;
	layout->y_78 = 120.0f;
	layout->x_7c = 37.0f;
	layout->y_80 = 142.0f;
	layout->x_84 = 0.0f;
	layout->y_88 = 125.0f;
	layout->x_8c = 37.0f;
	layout->y_90 = 128.0f;
	layout->x_94 = 0.0f;
	layout->y_98 = 108.0f;
	layout->x_9c = 36.0f;
	layout->y_a0 = 108.0f;
	layout->x_a4 = 320.0f;
	layout->y_a8 = 120.0f;
	layout->y_ac = 122.0f;
	layout->x_d0 = 0.0f;
	layout->y_d4 = 36.0f;
	layout->x_d8 = 170.0f;
	layout->y_dc = 39.0f;
	layout->x_e0 = 165.0f;
	layout->y_e4 = 58.0f;
	layout->x_e8 = 320.0f;
	layout->y_ec = 160.0f;
	layout->x_f0 = 0.0f;
	layout->y_f4 = 91.0f;
	layout->x_f8 = 36.0f;
	layout->y_fc = 91.0f;
	layout->x_100 = 0.0f;
	layout->y_104 = 108.0f;
	layout->x_108 = 36.0f;
	layout->x_10c = 480.0f;
	layout->y_110 = 156.0f;
	layout->x_114 = 480.0f;
	layout->y_118 = 185.0f;
	layout->x_11c = 480.0f;
	layout->y_120 = 214.0f;

	layout = get_hud_layout(0, 1, 0);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->x_8 = 125.0f;
	layout->x_10 = 120.0f;
	layout->x_20 = 515.0f;
	layout->x_28 = 515.0f;
	layout->x_38 = 513.0f;
	layout->x_40 = 513.0f;
	layout->x_70 = 36.0f;
	layout->x_d8 = 125.0f;
	layout->x_e0 = 125.0f;

	layout = get_hud_layout(1, 0, 0);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->x_b0 = 595.0f;
	layout->y_b4 = 204.0f;
	layout->x_b8 = 581.0f;
	layout->y_bc = 222.0f;
	layout->x_c0 = 679.0f;
	layout->y_c4 = 286.0f;
	layout->x_c8 = 603.0f;
	layout->y_cc = 324.0f;
	layout->y_ec = 120.0f;

	layout = get_hud_layout(1, 0, 1);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->y_4 += 204.0f;
	layout->y_c += 204.0f;
	layout->y_14 += 204.0f;
	layout->y_1c += 204.0f;
	layout->y_24 += 204.0f;
	layout->y_2c += 204.0f;
	layout->y_6c = 295.0f;
	layout->y_a8 += 204.0f;
	layout->y_ac += 204.0f;
	layout->x_b0 = 595.0f;
	layout->y_4c += 204.0f;
	layout->y_50 += 204.0f;
	layout->y_b4 = 416.0f;
	layout->y_54 += 204.0f;
	layout->y_5c += 204.0f;
	layout->x_b8 = 581.0f;
	layout->y_60 += 204.0f;
	layout->y_64 += 204.0f;
	layout->y_bc = 434.0f;
	layout->y_74 += 204.0f;
	layout->y_78 += 204.0f;
	layout->x_c0 = 679.0f;
	layout->y_80 += 204.0f;
	layout->y_88 += 204.0f;
	layout->y_c4 = 490.0f;
	layout->y_90 += 204.0f;
	layout->y_98 += 204.0f;
	layout->x_c8 = 603.0f;
	layout->y_a0 += 204.0f;
	layout->y_f4 += 204.0f;
	layout->y_cc = 528.0f;
	layout->y_fc += 204.0f;
	layout->y_104 += 204.0f;
	layout->x_e8 = 320.0f;
	layout->y_ec = 360.0f;

	layout = get_hud_layout(1, 1, 0);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->x_8 = 125.0f;
	layout->x_10 = 120.0f;
	layout->x_18 = 320.0f;
	layout->x_20 = 195.0f;
	layout->x_28 = 195.0f;
	layout->x_38 = 293.0f;
	layout->x_40 = 293.0f;
	layout->x_a4 = 160.0f;
	layout->x_48 = 320.0f;
	layout->x_58 = 284.0f;
	layout->x_70 = 36.0f;
	layout->x_b0 = 275.0f;
	layout->y_b4 = 416.0f;
	layout->x_b8 = 265.0f;
	layout->y_bc = 434.0f;
	layout->x_c0 = 334.0f;
	layout->y_c4 = 490.0f;
	layout->x_c8 = 277.0f;
	layout->y_cc = 529.0f;
	layout->y_a8 += 50.0f;
	layout->y_ac += 50.0f;
	layout->x_d8 = 130.0f;
	layout->x_e0 = 125.0f;
	layout->x_e8 = 160.0f;

	layout = get_hud_layout(1, 1, 1);
	source = get_hud_layout(0, 0, 0);
	copy_hud_layout(layout, source);
	layout->x_0 = 320.0f;
	layout->x_8 = 445.0f;
	layout->x_10 = 440.0f;
	layout->x_20 = 515.0f;
	layout->x_28 = 515.0f;
	layout->x_a4 = 480.0f;
	layout->x_68 = 320.0f;
	layout->x_70 = 356.0f;
	layout->x_7c = 357.0f;
	layout->x_b0 = 595.0f;
	layout->y_b4 = 416.0f;
	layout->x_b8 = 585.0f;
	layout->y_bc = 434.0f;
	layout->x_c0 = 654.0f;
	layout->y_c4 = 490.0f;
	layout->x_c8 = 597.0f;
	layout->y_cc = 529.0f;
	layout->x_84 = 320.0f;
	layout->x_8c = 357.0f;
	layout->x_94 = 320.0f;
	layout->x_9c = 356.0f;
	layout->x_e8 = 480.0f;
	layout->x_f0 = 320.0f;
	layout->x_f8 = 356.0f;
	layout->x_100 = 320.0f;
	layout->y_a8 += 50.0f;
	layout->y_ac += 50.0f;
	layout->x_108 = 356.0f;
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

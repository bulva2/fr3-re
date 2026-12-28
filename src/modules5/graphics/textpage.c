/* \modules5\graphics\textpage.c: texture page size calculations. Names are ours where unknown. */

#include <debug.h>

extern int compute_texture_blocks(int a, int b, int c);

// FUNCTION: 0x40f0b0
int compute_texture_blocks(int a, int b, int c)
{
	return (a * b * c + 0x7ff) >> 11;
}

// FUNCTION: 0x40f0c0
int compute_4_bit_texture_page_size(int a, int b, int c)
{
	if (b == c || (b >= 0x80 && c >= 0x80))
		return compute_texture_blocks(a, b, c);
	if (b == 0x80 && c < 0x40)
		c = 0x40;
	if (b > 0x80)
		c = ((c + 0x7f) / 0x80) * 0x80;
	else if (b == 0x40 && c < 0x40)
		c = 0x40;
	b = ((b + 0x1f) / 0x20) * 0x20;
	c = ((c + 0xf) / 0x10) * 0x10;
	return compute_texture_blocks(a, b, c);
}

// FUNCTION: 0x40f160
int compute_8_bit_texture_page_size(int a, int b, int c)
{
	if (b == c || (b >= 0x80 && c >= 0x40) || (b == 0x40 && c == 0x20))
		return compute_texture_blocks(a, b, c);
	if (b > 0x80)
		c = ((c + 0x3f) / 0x40) * 0x40;
	if (b == 0x80 && c < 0x40)
		c = 0x40;
	else if (b == 0x40 && c < 0x20)
		c = 0x20;
	b = ((b + 0xf) / 0x10) * 0x10;
	c = ((c + 0xf) / 0x10) * 0x10;
	return compute_texture_blocks(a, b, c);
}

// FUNCTION: 0x40f210
int compute_16_bit_texture_page_size(int a, int b, int c)
{
	if (b != c && (b < 0x40 || c < 0x40))
	{
#line 172 "\modules5\graphics\textpage.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Not supported non-square 16bit textures");
		return 0;
	}
	return compute_texture_blocks(a, b, c);
}

// FUNCTION: 0x40f250
int compute_32_bit_texture_page_size(int a, int b, int c)
{
	if (b == c || (b >= 0x40 && c >= 0x20) || (b == 0x20 && c == 0x10))
		return compute_texture_blocks(a, b, c);
	if (b > 0x40)
		c = ((c + 0x1f) / 0x20) * 0x20;
	if (b == 0x40 && c < 0x20)
		c = 0x20;
	else if (b == 0x20 && c < 0x10)
		c = 0x10;
	b = ((b + 7) / 8) * 8;
	c = ((c + 7) / 8) * 8;
	return compute_texture_blocks(a, b, c);
}

// FUNCTION: 0x40f2f0
int compute_texture_page_size(int bpp, int b, int c)
{
	switch (bpp)
	{
		case 4:
			return compute_4_bit_texture_page_size(bpp, b, c);
		case 8:
			return compute_8_bit_texture_page_size(bpp, b, c);
		case 16:
			return compute_16_bit_texture_page_size(bpp, b, c);
		case 32:
			return compute_32_bit_texture_page_size(bpp, b, c);
		default:
#line 260 "\modules5\graphics\textpage.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unsupported Texture Format (%d Bit)", bpp);
			return 0;
	}
}

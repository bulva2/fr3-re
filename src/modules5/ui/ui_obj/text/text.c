/* Object 226: wrapping a string to a width, copying a text's data.
   \modules5\ui\ui_obj\text\text.c: file name from Total Immersion Racing by link order; names are FR2's (the copy function: ours). */

#include <string.h>
#include <fontsys.h>
#include <ui_object.h>

// FUNCTION: 0x48bf10
void perform_word_wrap(wchar_t *text, int font_type, float max_x_size)
{
	wchar_t *ptr;
	wchar_t *last_space;
	wchar_t char_ptr[2];
	float this_string_length;

	save_current_font();
	set_font_type(font_type);
	if (get_font_string_length(text) > max_x_size)
	{
		ptr = text;

		while (*ptr)
		{
			char_ptr[0] = *ptr;
			last_space = 0;
			char_ptr[1] = 0;
			this_string_length = 0.0f;

			while (this_string_length < max_x_size && *ptr && *ptr != '\n')
			{
				if (*ptr == ' ')
					last_space = ptr;
				char_ptr[0] = *ptr;
				char_ptr[1] = 0;
				this_string_length += get_font_string_length(char_ptr);
				ptr++;
			}

			if (*ptr && last_space)
			{
				ptr = last_space + 1;
				*last_space = '\n';
			}
		}
	}
	restore_current_font();
}

// FUNCTION: 0x48bfd0
void copy_text_ui_object(UI_OBJECT *obj, TEXT_UI_OBJECT *new_text, UI_OBJECT *source, TEXT_UI_OBJECT *text)
{
	void *dst;
	void *src;

	copy_basic_ui_object(obj, &new_text->basic, source, &text->basic);
	dst = &new_text->x_justify_offset;
	src = &text->x_justify_offset;
	memcpy(dst, src, sizeof(TEXT_UI_OBJECT) - sizeof(BASIC_UI_OBJECT));
	new_text->text = 0;
	if (text->text)
		fn_set_ui_object_text[obj->type](obj, text->text);
}

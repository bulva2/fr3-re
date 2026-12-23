/* The message boxes (\fr3\source\ui\ui_scrns\ui_msgbx.c). */

#ifndef UI_MSGBX_H
#define UI_MSGBX_H

#include <ui_object.h>

extern void activate_a_popup_box(wchar_t *text, int is_query_box, UI_OBJECT_NOTIFY_FUNCTION function, int is_modal);
extern void deactivate_a_popup_box(void);
extern void a_message_box(wchar_t *text);
extern void a_message_box_without_ok_button(wchar_t *text);
extern void a_message_box_with_function(wchar_t *text, UI_OBJECT_NOTIFY_FUNCTION function);
extern void set_a_popup_box_button_text(wchar_t *button1_text, wchar_t *button2_text);
extern void set_a_popup_box_title(wchar_t *text);
extern int is_a_popup_active(void);
extern void activate_a_loading_box(wchar_t *text);
extern void deactivate_a_loading_box(void);

#endif

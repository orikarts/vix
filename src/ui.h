#pragma once

#include <ncurses.h>
#include "input.h"
#include "editor.h"

typedef struct {
    WINDOW* win_main;
    WINDOW* win_status;
    
    uint64_t viewport_offset;
    uint16_t screen_height;
    uint16_t screen_width;
    // uint16_t screen_width;
} ui_context;

uint8_t is_printable(char ch);

ui_context* ui_create(void);
void ui_destroy(ui_context* ui);

void ui_draw(ui_context* ui, editor_context* editor);
void ui_scroll(ui_context* ui, editor_context* editor, uint64_t prev_cursor_offset);

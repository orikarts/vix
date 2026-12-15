#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ncurses.h>
#include "input.h"
#include "buffer.h"
#include "editor.h"
#include "ui.h"

static uint8_t get_color(uint8_t ch);
static void draw_hex_byte(ui_context* ui, editor_context* editor, uint64_t offset);
static void draw_ascii_char(ui_context* ui, editor_context* editor, uint64_t offset);


#define COLOR_SELECTED 1
#define COLOR_PRINTABLE 2
#define COLOR_SPECIAL 3
#define COLOR_ZERO 4
#define COLOR_FF 5
#define COLOR_REGULAR 6
#define COLOR_PROMPT 7

ui_context* ui_create(void)
{
    ui_context* ui = (ui_context*)malloc(sizeof(ui_context));
    if(ui == NULL) exit(1);
    
    initscr();
    set_escdelay(25);
    // cbreak();
    raw();
    noecho();
    curs_set(0);
    start_color();
    use_default_colors();
    init_pair(COLOR_SELECTED, COLOR_BLACK, COLOR_WHITE);
    init_pair(COLOR_PRINTABLE, COLOR_GREEN, -1);
    init_pair(COLOR_SPECIAL, COLOR_YELLOW, -1);
    init_pair(COLOR_ZERO, COLOR_MAGENTA, -1);
    init_pair(COLOR_FF, COLOR_BLUE, -1);
    init_pair(COLOR_REGULAR, COLOR_WHITE, -1);
    init_pair(COLOR_PROMPT, COLOR_WHITE, COLOR_BLUE);
    // attroff(-1);
    
    refresh();

    int max_height = getmaxy(stdscr) + 1;
    if(max_height < 2) exit(1);

    ui->win_main = newwin(max_height - 1, 0, 0, 0);
    ui->win_status = newwin(1, 0, max_height - 2, 0);

    keypad(ui->win_main, TRUE);

    // wbkgd(ui->win_status, COLOR_PAIR(COLOR_SELECTED));
    
    ui->screen_height = getmaxy(ui->win_main) - 1;
    ui->screen_width = getmaxx(stdscr) + 1;
    ui->viewport_offset = 0;

    return ui;
}

void ui_destroy(ui_context* ui)
{
    delwin(ui->win_main);
    delwin(ui->win_status);
    endwin();
}

void ui_draw(ui_context* ui, editor_context* editor)
{

    // HEX PANE
    werase(ui->win_main);

    if (editor->buffer->size == 0 || ui->viewport_offset >= editor->buffer->size)
    {
        wrefresh(ui->win_main);
        return;
    }

    uint64_t end_offset = ui->viewport_offset + 16 * ui->screen_height;
    if (end_offset > editor->buffer->size)
    {
        end_offset = editor->buffer->size;
    }

    int line = 0;
    // uint8_t color;

    // Use < end_offset (exclusive) instead of <= to avoid -1 underflow
    for (uint64_t offset = ui->viewport_offset; offset < end_offset; offset++)
    {
        if (offset % 16 == 0)
        {
            if (line >= ui->screen_height)
                break; // break, don't return!
            mvwprintw(ui->win_main, line, 0, "%08lX  ", offset & ~((uint64_t)0xF));
            line++;
        }

        draw_hex_byte(ui, editor, offset);
        
        wprintw(ui->win_main, " ");
    }

    // ASCII PANE

    #define ASCII_STARTX (8+2+3*16+1)

    line = 0;

    for (uint64_t offset = ui->viewport_offset; offset < end_offset; offset++)
    {
        if (offset % 16 == 0)
        {
            if (line >= ui->screen_height)
                break;
            // Move cursor to the start of the ASCII column on the current line
            wmove(ui->win_main, line, ASCII_STARTX);
            line++;
        }

        draw_ascii_char(ui, editor, offset);
    }

    // STATUS BAR
    
    werase(ui->win_status);

    if(MODE_PROMPT == editor->mode)
    {
        curs_set(1);
        strcpy(editor->status_bar, editor->prompt);
    }
    else
    {
        curs_set(0);

        if(editor->status_hold)
        {
            editor->status_hold = 0;
        }
        else
        {
            const char *mode =
                editor->mode == MODE_NORMAL ? 
                "-- NORMAL --" :
                editor->mode == MODE_EDIT_HEX ? 
                "-- REPLACE (HEX) --" :
                editor->mode == MODE_EDIT_ASCII ? 
                "-- REPLACE (ASCII) --" : "UNKNOWN";

            #define OFFSET_DRAW_POS (8+2+16*3+16+1-8)

            sprintf(editor->status_bar, "%-*s%c %08lX", 
                OFFSET_DRAW_POS - 2,
                mode,
                editor->buffer->is_dirty ? '*' : ' ',
                editor->cursor_offset);
        }
    }

    mvwprintw(ui->win_status, 0, 0, "%s", editor->status_bar);
    
    wnoutrefresh(ui->win_main);
    wnoutrefresh(ui->win_status);

    doupdate();
}

static uint8_t get_color(uint8_t ch)
{

// #define COLOR_SELECTED 1
// #define COLOR_PRINTABLE 2
// #define COLOR_SPECIAL 3
// #define COLOR_ZERO 4
// #define COLOR_FF 5
// #define COLOR_REGULAR 6

    if (ch == 0)
        return COLOR_ZERO;
    if (ch == 0xFF)
        return COLOR_FF;
    if (ch < 0x20 || ch == 0x7F) // non-printable
        return COLOR_SPECIAL;
    if (20 <= ch && ch < 0x7F) // printable
        return COLOR_PRINTABLE;
    return COLOR_REGULAR; // the rest
}

uint8_t is_printable(char ch)
{
    if(0x20 <= ch && ch <= 0x7E) return 1;
    return 0;
}

// clanker generated slop, does work though
void ui_scroll(ui_context* ui, editor_context* editor, uint64_t prev_cursor_offset)
{
    #define BYTES_PER_ROW 16
    #define SCROLL_PADDING 3

    if (!ui || !editor || ui->screen_height <= 0 || editor->buffer->size == 0) {
        if (ui) ui->viewport_offset = 0;
        return;
    }

    // 1. Total rows in the file (ceiling division)
    size_t total_rows = (editor->buffer->size + BYTES_PER_ROW - 1) / BYTES_PER_ROW;

    // 2. Do not scroll if the entire file fits inside the screen height
    if (total_rows <= (size_t)ui->screen_height) {
        ui->viewport_offset = 0;
        return;
    }

    // 3. Clamp padding so top and bottom zones don't overlap on tiny screens
    int pad = SCROLL_PADDING;
    if (pad * 2 >= ui->screen_height) {
        pad = (ui->screen_height - 1) / 2;
    }

    size_t curr_row = editor->cursor_offset / BYTES_PER_ROW;
    size_t prev_row = prev_cursor_offset / BYTES_PER_ROW;
    size_t top_row  = ui->viewport_offset / BYTES_PER_ROW;

    // 4. Moving UP (or jumped above current viewport)
    if (curr_row < prev_row || curr_row < top_row) {
        if (curr_row < top_row + pad) {
            top_row = (curr_row >= (size_t)pad) ? (curr_row - pad) : 0;
        }
    }
    // 5. Moving DOWN (or jumped below current viewport)
    else if (curr_row > prev_row || curr_row >= top_row + ui->screen_height) {
        if (curr_row >= top_row + ui->screen_height - pad) {
            top_row = curr_row - (ui->screen_height - 1 - pad);
        }
    }

    // 6. Prevent scrolling past the end of the file
    size_t max_top_row = total_rows - ui->screen_height;
    if (top_row > max_top_row) {
        top_row = max_top_row;
    }

    // 7. Convert row back to byte offset
    ui->viewport_offset = top_row * BYTES_PER_ROW;

}

static void draw_ascii_char(ui_context* ui, editor_context* editor, uint64_t offset)
{
    uint8_t ch = buffer_get(editor->buffer, offset);
    int color;

    if(editor->cursor_offset == offset)
    {
        color = COLOR_SELECTED;
    }
    else
    {
        color = get_color(ch);
    }
    
    wattron(ui->win_main, COLOR_PAIR(color) | A_UNDERLINE);
    wprintw(ui->win_main, "%c", is_printable(ch) ? ch : '.');
    wattroff(ui->win_main, COLOR_PAIR(color) | A_UNDERLINE);
}

static void draw_hex_byte(ui_context* ui, editor_context* editor, uint64_t offset)
{
    uint8_t hexbyte = buffer_get(editor->buffer, offset);

    if(editor->cursor_offset == offset)
    {
        if (editor->mode == MODE_EDIT_HEX)
        {
            int color_high, color_low;

            if (NIBBLE_HIGH == editor->nibble)
            {
                color_high = COLOR_SELECTED;
                color_low = get_color(hexbyte);
            }
            else
            {
                color_high = get_color(hexbyte);
                color_low = COLOR_SELECTED;
            }
            wattron(ui->win_main, COLOR_PAIR(color_high));
            wprintw(ui->win_main, "%X", (hexbyte >> 4) & 0x0F);
            wattroff(ui->win_main, COLOR_PAIR(color_high));

            wattron(ui->win_main, COLOR_PAIR(color_low));
            wprintw(ui->win_main, "%X", hexbyte & 0x0F);
            wattroff(ui->win_main, COLOR_PAIR(color_low));
        }
        else
        {
            wattron(ui->win_main, COLOR_PAIR(COLOR_SELECTED));
            wprintw(ui->win_main, "%02X", hexbyte);
            wattroff(ui->win_main, COLOR_PAIR(COLOR_SELECTED));
        }
    }
    else
    {
        int color = get_color(hexbyte);
        wattron(ui->win_main, COLOR_PAIR(color));
        wprintw(ui->win_main, "%02X", hexbyte);
        wattroff(ui->win_main, COLOR_PAIR(color));
    }

}

#pragma once

#include <stdint.h>
#include "buffer.h"

typedef enum {
    MODE_NORMAL,
    MODE_EDIT_HEX,
    MODE_EDIT_ASCII,
    MODE_PROMPT
} editor_mode_e;

typedef enum {
    NIBBLE_HIGH,
    NIBBLE_LOW
} current_nibble_e;

typedef struct {
    hex_buffer* buffer;
    char* filepath;

    uint64_t cursor_offset;
    // uint64_t viewport_offset;

    editor_mode_e mode;
    current_nibble_e nibble;
    uint8_t running;
    char status_bar[256];
    
    char prompt[256];
    uint16_t prompt_cursor;
    uint8_t status_hold;
} editor_context;

editor_context* editor_create(char* filepath);
uint8_t editor_open(editor_context* editor, char const* filepath);
uint8_t editor_save(editor_context* editor, char const* filepath);

void editor_cursor_offset_set(editor_context* editor, uint64_t offset);
void editor_cursor_offset_move(editor_context* editor, int64_t offset, uint8_t force);
void editor_nibble_write_next(editor_context* editor, uint8_t nibble);
uint8_t editor_nibble_move(editor_context* editor, int8_t dir);

void editor_prompt_add(editor_context* editor, uint8_t ch);
void editor_prompt_remove(editor_context* editor);
void editor_prompt_run(editor_context* editor);

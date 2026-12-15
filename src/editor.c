#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <inttypes.h>
#include "editor.h"

editor_context* editor_create(char* filepath)
{
    editor_context* editor = malloc(sizeof(editor_context));
    if(editor == NULL) exit(1);

    editor->buffer = buffer_create(100);
    editor->filepath = filepath;
    editor->cursor_offset = 0;
    editor->mode = MODE_NORMAL;
    editor->status_bar[0] = 0;
    editor->prompt[0] = 0;
    editor->prompt_cursor = 0;
    editor->status_hold = 0;
    // editor->need_clearing = 0;
    // editor->viewport_offset = 0;
    editor->nibble = NIBBLE_HIGH;
    editor->running = 1;

    return editor;
}

uint8_t editor_open(editor_context* editor, char const* filepath)
{
    FILE* fp;
    if(filepath != NULL)
    {
        fp = fopen(filepath, "rb");
    }
    else
    {
        fp = fopen(editor->filepath, "rb");
    }
    if(fp == NULL)
    {
        snprintf(editor->status_bar, 30, "%s", strerror(errno));
        editor->status_hold = 1;
        return 0;
    }
    buffer_load_stream(editor->buffer, fp); 
    fclose(fp);
    editor->cursor_offset = 0;
    // editor->nibble = NIBBLE_HIGH;

    editor->buffer->is_dirty = 0;
    return 1;
}

uint8_t editor_save(editor_context* editor, char const* filepath)
{
    FILE* fp;
    if(filepath != NULL)
    {
        fp = fopen(filepath, "wb");
    }
    else
    {
        fp = fopen(editor->filepath, "wb");
    }
    if(fp == NULL)
    {
        snprintf(editor->status_bar, 30, "%s", strerror(errno));
        editor->status_hold = 1;
        return 0;
    }
    buffer_save_stream(editor->buffer, fp); 
    fclose(fp);
    editor->buffer->is_dirty = 0;
    return 1;
}

void editor_cursor_offset_set(editor_context* editor, uint64_t offset)
{
    if(editor->buffer->size == 0) return;

    editor->cursor_offset = 
    (offset >= editor->buffer->size)                    ?
    editor->buffer->size - 1    :
    offset;

}

void editor_cursor_offset_move(editor_context* editor, int64_t offset, uint8_t force)
{
    if(editor->buffer->size == 0) return;

    __int128_t cursor_offset = (__int128_t)editor->cursor_offset;
    if(cursor_offset + offset < 0)
    {
        if(force) editor->cursor_offset = 0;
    }
    else if(cursor_offset + offset >= editor->buffer->size)
    {
        if(force) editor->cursor_offset = editor->buffer->size - 1;
    }
    else editor->cursor_offset += offset; 

}

uint8_t editor_nibble_move(editor_context* editor, int8_t dir)
{
    if (dir < 0)
    {
        if (editor->nibble == NIBBLE_LOW)
        {
            editor->nibble = NIBBLE_HIGH;
        }
        else
        {
            if (editor->cursor_offset == 0) return 0;
            editor->nibble = NIBBLE_LOW;
            editor_cursor_offset_move(editor, -1, 1);
        }
    }
    else if(dir > 0)
    {
        if (editor->nibble == NIBBLE_HIGH)
        {
            editor->nibble = NIBBLE_LOW;
        }
        else
        {
            if (editor->cursor_offset == editor->buffer->size - 1)
                return 0;
            editor->nibble = NIBBLE_HIGH;
            editor_cursor_offset_move(editor, 1, 1);
        }
    }
    return 1;
}

void editor_nibble_write_next(editor_context* editor, uint8_t nibble)
{
    uint8_t data = buffer_get(editor->buffer, editor->cursor_offset);

    if(editor->nibble == NIBBLE_HIGH)
    {
        data = (data & 0x0F) | (nibble << 4);
    }
    else
    {
        data = (data & 0xF0) | (nibble);
    }
    buffer_set(editor->buffer, editor->cursor_offset, data);
    if(!editor_nibble_move(editor, 1)) editor->mode = MODE_NORMAL;

}


// TODO
void editor_prompt_run(editor_context* editor)
{
    
    // proceed only if first token is :
    
    // build tree of possible commands with force! support
    
    
    if(strlen(editor->prompt) < 2)
        return;
    
    // tokenize prompt
    char* endptr;
    uint64_t offset = strtoull(&editor->prompt[1], &endptr, 0);

    if (endptr != &editor->prompt[1])
    {
        editor_cursor_offset_set(editor, offset);
        return;
    }

    char const *token1 = strtok(&editor->prompt[1], " ");
    

    char const *token2 = strtok(NULL, " ");

    //:w, 
    //:wq, 
    //:q, 
    //:o 

    if(strcmp(token1, "w") == 0)
    {
        // char const *token2 = strtok(&editor->prompt[1], " ");
        // if(token2 != NULL)
        // {

        // }

        // if theres another token - its filename for writing


        if(editor_save(editor, token2))
        {
            strcpy(editor->status_bar, "Saved");
            editor->status_hold = 1;
        }

    }


    else if(strcmp(token1, "q") == 0)
    {
        if(editor->buffer->is_dirty)
        {
            strcpy(editor->status_bar, "Unsaved changes");
            editor->status_hold = 1;
        }
        else
        {
            editor->running = 0;
        }
    }
    


    else if(strcmp(token1, "q!") == 0)
    {
        editor->running = 0;
    }


    else if(strcmp(token1, "wq") == 0)
    {
        if(editor_save(editor, token2))
        {
            editor->running = 0;
        }
    }

    else if(strcmp(token1, "o") == 0)
    {

        if(editor->buffer->is_dirty)
        {
            strcpy(editor->status_bar, "Unsaved changes");
            editor->status_hold = 1;
        }
        else
        {
            editor_open(editor, token2);
        }
        
    }


    else if(strcmp(token1, "o!") == 0)
    {
        editor_open(editor, token2);
    }


    else
    {
        strcpy(editor->status_bar, "Unknown command");
        editor->status_hold = 1;
    }

    return;
}

#define PROMPT_WIDTH 20

//           v 10
// PROMPPROMP_

void editor_prompt_add(editor_context* editor, uint8_t ch)
{
    if(editor->prompt_cursor + 1 < PROMPT_WIDTH)
    {
        editor->prompt[++editor->prompt_cursor] = ch;
        editor->prompt[editor->prompt_cursor + 1] = 0;
    }
}

void editor_prompt_remove(editor_context* editor)
{
    editor->prompt[editor->prompt_cursor] = 0;
    if(editor->prompt_cursor > 0) editor->prompt_cursor--;
}

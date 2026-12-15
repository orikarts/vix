#include <stdio.h>
#include <string.h>
#include <ncurses.h>
#include "input.h"
#include "editor.h"
#include "ui.h"

#define KEY_ESCAPE 27

// input_context* input_create()
// {
//     input_context* input = malloc(sizeof(input_context));
//     if(input == NULL) exit(1);
//     return input;
// }

void input_process(editor_context* editor, ui_context* ui)
{
    uint64_t prev_cursor_offset = editor->cursor_offset;
    int key = wgetch(ui->win_main);
    const char* name = keyname(key);

    // NORMAL
    if(MODE_NORMAL == editor->mode)
    {
        if (key == KEY_UP)
        {
            editor_cursor_offset_move(editor, -16, 0);
        }
        else if (key == KEY_DOWN)
        {
            editor_cursor_offset_move(editor, 16, 0);
        }
        else if (key == KEY_LEFT)
        {
            editor_cursor_offset_move(editor, -1, 0);
        }
        else if (key == KEY_RIGHT)
        {
            editor_cursor_offset_move(editor, 1, 0);
        }
        else if (key == KEY_PPAGE) // page up
        {
            editor_cursor_offset_move(editor, -16 * ui->screen_height, 1);
        }
        else if (key == KEY_NPAGE) // page down
        {
            editor_cursor_offset_move(editor, 16 * ui->screen_height, 1);
        }
        else if (key == KEY_HOME)
        {
            editor_cursor_offset_set(editor, editor->cursor_offset & ~((uint64_t)0xF));
        }
        else if (key == KEY_END)
        {
            editor_cursor_offset_set(editor, (editor->cursor_offset & ~((uint64_t)0xF)) + 15);
        }
        else if (strcmp(name, "kHOM5") == 0)
        {
            editor_cursor_offset_set(editor, 0);
        }
        else if (strcmp(name, "kEND5") == 0)
        {
            editor_cursor_offset_set(editor, editor->buffer->size - 1);
        }
        else if(key == 'R')
        {
            editor->nibble = NIBBLE_HIGH;
            editor->mode = MODE_EDIT_HEX;
        }
        else if(key == ':')
        {
            strcpy(editor->prompt, ":");
            editor->prompt_cursor = 0;
            editor->mode = MODE_PROMPT;
        }
    }
    // EDIT HEX
    else if(MODE_EDIT_HEX == editor->mode)
    {
        if(key == KEY_ESCAPE)
        {
            editor->mode = MODE_NORMAL;
        }
        else if (key == '\t')
        {
            editor->mode = MODE_EDIT_ASCII;
        }
        else if (key == KEY_UP)
        {
            editor_cursor_offset_move(editor, -16, 0);
        }
        else if (key == KEY_DOWN)
        {
            editor_cursor_offset_move(editor, 16, 0);
        }
        else if (key == KEY_LEFT)
        {
            editor_nibble_move(editor, -1);
        }
        else if (key == KEY_RIGHT)
        {
            editor_nibble_move(editor, 1);
        }
        // data input
        else if('0' <= key && key <= '9')
        {
            editor_nibble_write_next(editor, key - '0');
        }
        else if('a' <= key && key <= 'f')
        {
            editor_nibble_write_next(editor, key - 'a' + 0xA);
        }
    }
    else if(MODE_EDIT_ASCII == editor->mode)
    {
        if(key == KEY_ESCAPE)
        {
            editor->mode = MODE_NORMAL;
        }

        else if (key == '\t')
        {
            editor->mode = MODE_EDIT_HEX;
        }
        else if (key == KEY_UP)
        {
            editor_cursor_offset_move(editor, -16, 0);
        }
        else if (key == KEY_DOWN)
        {
            editor_cursor_offset_move(editor, 16, 0);
        }
        else if (key == KEY_LEFT)
        {
            editor_cursor_offset_move(editor, -1, 0);
        }
        else if (key == KEY_RIGHT)
        {
            editor_cursor_offset_move(editor, 1, 0);
        }
        else if(is_printable(key))
        {
            buffer_set(editor->buffer, editor->cursor_offset, (uint8_t)key);
            if(editor->cursor_offset == editor->buffer->size - 1)
            {
                editor->mode = MODE_NORMAL;
            }
            else
            {
                editor_cursor_offset_move(editor, 1, 0);
            }
        }
    }

    // PROMPT
    else if(MODE_PROMPT == editor->mode)
    {
        

        /*
        reset status message

        process character input:
            add/insert/remove chars to command buffer(prompt),
            move prompt cursor, move prompt viewport of cursor out of bounds

        maybe move printing status bar to separate function
        and implement interface for prompt(like move, insert, remove)
        */

        if (key == KEY_ESCAPE)
        {
            editor->mode = MODE_NORMAL;
        }

        else if (is_printable(key))
        {
            editor_prompt_add(editor, key);
        }
        else if (key == KEY_BACKSPACE)
        {
            editor_prompt_remove(editor);
            if(strlen(editor->prompt) == 0) 
                editor->mode = MODE_NORMAL;
        }
        else if (key == '\n' || key == KEY_ENTER)
        {
            editor_prompt_run(editor);
            editor->mode = MODE_NORMAL;
        }


        
        
    }

    ui_scroll(ui, editor, prev_cursor_offset);

}

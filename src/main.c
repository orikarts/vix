#include <stddef.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

#include "editor.h"
#include "buffer.h"
#include "input.h"
#include "ui.h"

int main(int argc, char** argv)
{
    if(argc != 2)
    {
        fprintf(stderr, "Usage: vix [filename]\n");
        exit(1);
    }
    
    FILE* fp = fopen(argv[1], "r");
    if(fp == NULL)
    {
        fprintf(stderr, "\'%s\': %s\n", argv[1], strerror(errno));
        exit(1);
    }
    
    editor_context* editor = editor_create(argv[1]);
    editor_open(editor, NULL);
    ui_context* ui = ui_create();

    while(editor->running)
    {
        ui_draw(ui, editor);
        input_process(editor, ui);
    }
    
    ui_destroy(ui);

    return 0;
}

#pragma once

#include <stdlib.h>
#include "editor.h"
#include "ui.h"

// typedef struct {
//     char prompt[256];
// } input_context;

// input_context* input_create();

void input_process(editor_context* editor, ui_context* ui);

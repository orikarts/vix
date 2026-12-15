#pragma once

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

typedef struct {
    uint8_t* data;
    uint64_t size;
    uint64_t capacity;
    uint8_t is_dirty;
} hex_buffer;

hex_buffer* buffer_create(uint64_t capacity);
void buffer_destroy(hex_buffer* buf);

void buffer_load_stream(hex_buffer* buf, FILE* stream);
void buffer_save_stream(hex_buffer* buf, FILE* stream);

uint8_t buffer_get(hex_buffer* buf, uint64_t offset);
void buffer_set(hex_buffer* buf, uint64_t offset, uint8_t data);

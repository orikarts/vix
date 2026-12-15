#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "buffer.h"

hex_buffer* buffer_create(uint64_t capacity)
{
    hex_buffer* buf = malloc(sizeof(hex_buffer));
    if(buf == NULL) exit(1);

    buf->data = malloc(capacity);
    if(buf->data == NULL) exit(1);

    buf->capacity = capacity;
    buf->size = 0;
    buf->is_dirty = 0;

    return buf;
}

void buffer_destroy(hex_buffer* buf)
{
    free(buf->data);
    free(buf);
}

void buffer_load_stream(hex_buffer* buf, FILE* stream)
{
    if(stream == NULL)
    {
        fprintf(stderr, "vix: %s\n", strerror(errno));
        exit(1);
    }
    fseek(stream, 0, SEEK_END);
    uint64_t fsize = ftell(stream);
    
    uint8_t* temp = realloc(buf->data, fsize);
    if(temp == NULL) exit(1);
    
    buf->data = temp;
    buf->size = fsize;
    buf->capacity = fsize;

    fseek(stream, 0, SEEK_SET);
    fread(buf->data, sizeof(uint8_t), buf->size, stream);
}

void buffer_save_stream(hex_buffer* buf, FILE* stream)
{
    if(stream == NULL) exit(1);
    fseek(stream, 0, SEEK_SET);
    fwrite(buf->data, sizeof(uint8_t), buf->size, stream);
}

uint8_t buffer_get(hex_buffer* buf, uint64_t offset)
{
    if(offset < buf->size)
    {
        return buf->data[offset];
    }
    exit(1);
}

void buffer_set(hex_buffer* buf, uint64_t offset, uint8_t data)
{
    if(offset < buf->size)
    {
        buf->data[offset] = data;
        if(!buf->is_dirty) buf->is_dirty = 1;
    }
    else
        exit(1);
}

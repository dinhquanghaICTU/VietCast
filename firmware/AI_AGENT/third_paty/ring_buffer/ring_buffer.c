#include "ring_buffer.h"

#include <string.h>

static inline size_t rb_next_index(size_t idx, size_t size)
{
    size_t next = idx + 1;
    return (next >= size) ? 0 : next;
}

bool rb_init(ring_buffer_t *rb, uint8_t *buf, size_t size)
{
    if (!rb || !buf || size < 2) {
        return false;
    }
    rb->buffer = buf;
    rb->size = size;
    rb->head = 0;
    rb->tail = 0;
    return true;
}

void rb_reset(ring_buffer_t *rb)
{
    if (!rb) {
        return;
    }
    rb->head = 0;
    rb->tail = 0;
}

bool rb_is_empty(const ring_buffer_t *rb)
{
    if (!rb) {
        return true;
    }
    return (rb->head == rb->tail);
}

bool rb_is_full(const ring_buffer_t *rb)
{
    if (!rb || rb->size < 2) {
        return true;
    }
    return (rb_next_index(rb->head, rb->size) == rb->tail);
}

size_t rb_available(const ring_buffer_t *rb)
{
    if (!rb || rb->size < 2) {
        return 0;
    }
    size_t head = rb->head;
    size_t tail = rb->tail;
    if (head >= tail) {
        return head - tail;
    }
    return rb->size - tail + head;
}

size_t rb_free_space(const ring_buffer_t *rb)
{
    if (!rb || rb->size < 2) {
        return 0;
    }
    return (rb->size - 1) - rb_available(rb);
}

bool rb_push(ring_buffer_t *rb, uint8_t byte)
{
    if (!rb || !rb->buffer || rb->size < 2) {
        return false;
    }
    size_t next = rb_next_index(rb->head, rb->size);
    if (next == rb->tail) {
        return false; /* Full */
    }
    rb->buffer[rb->head] = byte;
    rb->head = next;
    return true;
}

bool rb_pop(ring_buffer_t *rb, uint8_t *byte)
{
    if (!rb || !rb->buffer || !byte || rb->size < 2) {
        return false;
    }
    if (rb->head == rb->tail) {
        return false; /* Empty */
    }
    *byte = rb->buffer[rb->tail];
    rb->tail = rb_next_index(rb->tail, rb->size);
    return true;
}

bool rb_peek(const ring_buffer_t *rb, uint8_t *byte)
{
    if (!rb || !rb->buffer || !byte || rb->size < 2) {
        return false;
    }
    if (rb->head == rb->tail) {
        return false;
    }
    *byte = rb->buffer[rb->tail];
    return true;
}

size_t rb_write(ring_buffer_t *rb, const uint8_t *data, size_t len)
{
    if (!rb || !data || len == 0) {
        return 0;
    }
    size_t written = 0;
    while (written < len && rb_push(rb, data[written])) {
        written++;
    }
    return written;
}

size_t rb_read(ring_buffer_t *rb, uint8_t *out, size_t len)
{
    if (!rb || !out || len == 0) {
        return 0;
    }
    size_t read_cnt = 0;
    while (read_cnt < len && rb_pop(rb, &out[read_cnt])) {
        read_cnt++;
    }
    return read_cnt;
}

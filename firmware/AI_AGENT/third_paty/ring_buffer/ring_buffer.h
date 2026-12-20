#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Lock-free Single-Producer / Single-Consumer (SPSC) Ring Buffer.
 *        Pure C - dung duoc cho ca ESP32-S3 va STM32F411.
 *        Suc chua thuc te = (size - 1) bytes.
 */
typedef struct {
    uint8_t *buffer;
    size_t size;
    volatile size_t head;   /* Chi so ghi (producer) */
    volatile size_t tail;   /* Chi so doc (consumer) */
} ring_buffer_t;

/**
 * @brief Khoi tao ring buffer voi mang tinh/dong da cap phat san.
 * @param rb   Con tro toi struct ring_buffer_t
 * @param buf  Mang byte luu du lieu
 * @param size Kich thuoc mang (>= 2)
 * @return true neu hop le, false neu tham so sai
 */
bool rb_init(ring_buffer_t *rb, uint8_t *buf, size_t size);

/**
 * @brief Xoa sach du lieu trong ring buffer.
 */
void rb_reset(ring_buffer_t *rb);

/**
 * @brief Kiem tra ring buffer co dang rong khong.
 */
bool rb_is_empty(const ring_buffer_t *rb);

/**
 * @brief Kiem tra ring buffer co dang day khong.
 */
bool rb_is_full(const ring_buffer_t *rb);

/**
 * @brief So byte hien co san de doc.
 */
size_t rb_available(const ring_buffer_t *rb);

/**
 * @brief So byte con trong co the ghi them.
 */
size_t rb_free_space(const ring_buffer_t *rb);

/**
 * @brief Day 1 byte vao ring buffer.
 * @return true neu thanh cong, false neu buffer day.
 */
bool rb_push(ring_buffer_t *rb, uint8_t byte);

/**
 * @brief Lay 1 byte ra khoi ring buffer.
 * @return true neu thanh cong, false neu buffer rong.
 */
bool rb_pop(ring_buffer_t *rb, uint8_t *byte);

/**
 * @brief Xem truoc 1 byte o dau hang doi ma khong xoa khoi buffer.
 */
bool rb_peek(const ring_buffer_t *rb, uint8_t *byte);

/**
 * @brief Ghi nhieu byte vao ring buffer.
 * @return So byte thuc te da ghi duoc.
 */
size_t rb_write(ring_buffer_t *rb, const uint8_t *data, size_t len);

/**
 * @brief Doc nhieu byte ra khoi ring buffer.
 * @return So byte thuc te da doc duoc.
 */
size_t rb_read(ring_buffer_t *rb, uint8_t *out, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* __RING_BUFFER_H__ */

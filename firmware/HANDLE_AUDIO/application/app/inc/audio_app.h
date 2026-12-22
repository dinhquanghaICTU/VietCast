#ifndef __AUDIO_APP_H__
#define __AUDIO_APP_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AUDIO_STATE_INIT = 0,       /* Khoi tao WM8978 + DSP + DMA */
    AUDIO_STATE_WARMUP,         /* Cho 300ms chong tieng bup roi mo tieng */
    AUDIO_STATE_KARAOKE,        /* Che do hat Karaoke (Bolero Echo + Reverb) */
    AUDIO_STATE_MEETING,        /* Che do Hop / Livestream (Giong trong, sach) */
    AUDIO_STATE_MUTE,           /* Tam tat tieng */
    AUDIO_STATE_ERROR           /* Loi I2C / DMA -> tat tieng an toan & tu khoi phuc */
} audio_state_t;

typedef enum {
    AUDIO_CMD_SET_STATE = 0,    /* Doi trang thai cu the (p1 = audio_state_t) */
    AUDIO_CMD_CYCLE_MODE,       /* Chuyen qua lan luot 8 che do vang kieu XOX K10 */
    AUDIO_CMD_SET_DSP_MODE,     /* Chon truc tiep 1 che do vang (p1 = vocal_mode_t 0..7) */
    AUDIO_CMD_SET_MIC_GAIN,     /* p1 = 0..63, p2 = boost_20db (0/1) */
    AUDIO_CMD_SET_HP_VOL,       /* p1 = 0..63 */
    AUDIO_CMD_SET_ECHO,         /* f1 = wet (0..1), f2 = feedback (0..0.85), p1 = delay_ms */
    AUDIO_CMD_SET_REVERB,       /* f1 = wet (0..1), f2 = decay (0..0.88), f3 = damp (0.1..0.7) */
    AUDIO_CMD_SET_EQ,           /* f1 = bass_db, f2 = mid_db, f3 = treble_db */
    AUDIO_CMD_FAULT             /* Bao loi DMA tu monitor_task (p1 = fault_mask) */
} audio_cmd_type_t;

typedef struct {
    audio_cmd_type_t type;
    uint32_t         p1;
    uint32_t         p2;
    float            f1;
    float            f2;
    float            f3;
} audio_cmd_t;

typedef struct {
    audio_state_t state;
    audio_state_t next_state;

    uint32_t sample_rate;
    uint8_t  mic_gain;          /* 0..63 */
    uint8_t  hp_volume;         /* 0..63 */
    bool     music_enable;
    uint32_t last_fault;
} audio_app_t;

/**
 * @brief Khoi tao hang doi lenh + tao 3 FreeRTOS Task:
 *        - audio_sm_task (Prio 4): State Machine + dieu khien WM8978/DSP
 *        - control_task  (Prio 3): Nut nhan KEY + (sau nay: ADC bien tro & UART ESP32)
 *        - monitor_task  (Prio 1): Giam sat DMA fault, in log VU, nhay LED heartbeat
 *        (Audio DSP van chay trong ngat DMA Priority 4 -> 0ms jitter!)
 */
bool          audio_app_start_tasks(void);

/**
 * @brief Gui lenh dieu khien an toan tu bat ky Task nao vao State Machine (qua Queue).
 */
bool          audio_app_send_cmd(const audio_cmd_t *cmd);

/**
 * @brief Ham tien ich doi trang thai nhanh (day vao Queue).
 */
bool          audio_app_set_state(audio_state_t next);

audio_state_t audio_app_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* __AUDIO_APP_H__ */

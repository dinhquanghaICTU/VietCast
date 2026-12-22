#ifndef __VOCAL_DSP_H__
#define __VOCAL_DSP_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


typedef enum {
    VOCAL_MODE_DRY = 0,         /* 0: Giong moc / Hop (tat vang, loc sach) */
    VOCAL_MODE_STUDIO,          /* 1: Phong thu / Livestream (vang cuc min) */
    VOCAL_MODE_POP,             /* 2: Nhac tre / Ballad (sang, gon) */
    VOCAL_MODE_BOLERO,          /* 3: Nhac vang / Bolero (am, ngot, nhe hoi) */
    VOCAL_MODE_KTV,             /* 4: Phong Karaoke KTV (vang deu, day) */
    VOCAL_MODE_HALL,            /* 5: Hoi truong / San khau (Reverb ngan dai) */
    VOCAL_MODE_ECHO_HEAVY,      /* 6: Nhai day kieu XOX K10 / Loa keo keo */
    VOCAL_MODE_MC_LIVE,         /* 7: MC / Noi chuyen Livestream (noi giong) */
    VOCAL_MODE_COUNT
} vocal_mode_t;

typedef struct {
    bool     gate_enable;
    float    gate_open_thresh;
    float    gate_close_thresh;

    float    hpf_fc;            /* Tan so cat u (Hz) */
    float    demud_db;          /* Cat om/duc tai 280-300 Hz (dB) */
    float    eq_bass_db;        /* Low-Shelf 180 Hz (-12..+12 dB) */
    float    eq_mid_db;         /* Presence 3 kHz   (-12..+12 dB) */
    float    eq_treble_db;      /* High-Shelf 8.5k  (-12..+12 dB) */

    bool     comp_enable;
    float    comp_makeup;       /* He so bu am luong sau nen */

    float    echo_wet;          /* 0.0 .. 1.0 */
    float    echo_feedback;     /* 0.0 .. 0.85 */
    uint16_t echo_delay_ms;     /* 40 .. 220 ms */

    float    reverb_wet;        /* 0.0 .. 1.0 */
    float    reverb_decay;      /* 0.0 .. 0.88 */
    float    reverb_damp;       /* 0.1 .. 0.7 (cang cao duoi vang cang am) */
} vocal_dsp_params_t;

void         vocal_dsp_init(uint32_t sample_rate);
void         vocal_dsp_set_mode(vocal_mode_t mode);
vocal_mode_t vocal_dsp_next_mode(void);
vocal_mode_t vocal_dsp_get_mode(void);
const char  *vocal_dsp_get_mode_name(vocal_mode_t mode);

void         vocal_dsp_set_eq(float bass_db, float mid_db, float treble_db);
void         vocal_dsp_set_echo(float wet_0_1, float feedback_0_085, uint16_t delay_ms);
void         vocal_dsp_set_reverb(float wet_0_1, float decay_0_088, float damp_01_07);
void         vocal_dsp_set_gate(bool enable, float open_thresh, float close_thresh);

int16_t      vocal_dsp_process_sample(int16_t input);

#ifdef __cplusplus
}
#endif

#endif /* __VOCAL_DSP_H__ */

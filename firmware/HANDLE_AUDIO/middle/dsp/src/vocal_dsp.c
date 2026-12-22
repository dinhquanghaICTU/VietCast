#include "vocal_dsp.h"

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

/* 220 ms @ 48 kHz = 10560 samples (~21.1 KB SRAM) */
#define DSP_MAX_ECHO_SAMPLES    10560U

/* Schroeder / Freeverb Reverb @ 48 kHz (so nguyen to chong u kim loai, ~15.2 KB SRAM) */
#define RVB_COMB0_LEN           1429U   /* ~29.8 ms */
#define RVB_COMB1_LEN           1607U   /* ~33.5 ms */
#define RVB_COMB2_LEN           1789U   /* ~37.3 ms */
#define RVB_COMB3_LEN           1993U   /* ~41.5 ms */
#define RVB_AP0_LEN             241U    /* ~5.0 ms */
#define RVB_AP1_LEN             557U    /* ~11.6 ms */

/* ==================== BIQUAD IIR FILTER ==================== */
typedef struct {
    float b0, b1, b2;
    float a1, a2;
    float z1, z2;
} biquad_t;

static inline float biquad_run(biquad_t *f, float x)
{
    float y = f->b0 * x + f->z1;
    f->z1   = f->b1 * x - f->a1 * y + f->z2;
    f->z2   = f->b2 * x - f->a2 * y;
    return y;
}

static void biquad_calc_hpf(biquad_t *f, float fs, float fc, float q)
{
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0);
    float alpha = sn / (2.0f * q);
    float a0 = 1.0f + alpha;
    f->b0 = ((1.0f + cs) * 0.5f) / a0;
    f->b1 = -(1.0f + cs) / a0;
    f->b2 = ((1.0f + cs) * 0.5f) / a0;
    f->a1 = (-2.0f * cs) / a0;
    f->a2 = (1.0f - alpha) / a0;
}

static void biquad_calc_lpf(biquad_t *f, float fs, float fc, float q)
{
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0);
    float alpha = sn / (2.0f * q);
    float a0 = 1.0f + alpha;
    f->b0 = ((1.0f - cs) * 0.5f) / a0;
    f->b1 = (1.0f - cs) / a0;
    f->b2 = ((1.0f - cs) * 0.5f) / a0;
    f->a1 = (-2.0f * cs) / a0;
    f->a2 = (1.0f - alpha) / a0;
}

static void biquad_calc_peaking(biquad_t *f, float fs, float fc, float q, float gain_db)
{
    float A = powf(10.0f, gain_db / 40.0f);
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0);
    float alpha = sn / (2.0f * q);
    float a0 = 1.0f + alpha / A;
    f->b0 = (1.0f + alpha * A) / a0;
    f->b1 = (-2.0f * cs) / a0;
    f->b2 = (1.0f - alpha * A) / a0;
    f->a1 = (-2.0f * cs) / a0;
    f->a2 = (1.0f - alpha / A) / a0;
}

static void biquad_calc_low_shelf(biquad_t *f, float fs, float fc, float gain_db)
{
    float A = powf(10.0f, gain_db / 40.0f);
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0);
    float sq = 2.0f * sqrtf(A) * (sn * 0.70710678f);
    float a0 = (A + 1.0f) + (A - 1.0f) * cs + sq;
    f->b0 = (A * ((A + 1.0f) - (A - 1.0f) * cs + sq)) / a0;
    f->b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cs)) / a0;
    f->b2 = (A * ((A + 1.0f) - (A - 1.0f) * cs - sq)) / a0;
    f->a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cs)) / a0;
    f->a2 = ((A + 1.0f) + (A - 1.0f) * cs - sq) / a0;
}

static void biquad_calc_high_shelf(biquad_t *f, float fs, float fc, float gain_db)
{
    float A = powf(10.0f, gain_db / 40.0f);
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0);
    float sq = 2.0f * sqrtf(A) * (sn * 0.70710678f);
    float a0 = (A + 1.0f) - (A - 1.0f) * cs + sq;
    f->b0 = (A * ((A + 1.0f) + (A - 1.0f) * cs + sq)) / a0;
    f->b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cs)) / a0;
    f->b2 = (A * ((A + 1.0f) + (A - 1.0f) * cs - sq)) / a0;
    f->a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cs)) / a0;
    f->a2 = ((A + 1.0f) - (A - 1.0f) * cs - sq) / a0;
}

/* ==================== REVERB COMB & ALL-PASS ==================== */
typedef struct {
    int16_t *buf;
    uint32_t len;
    uint32_t idx;
    float    lpf;
} comb_t;

typedef struct {
    int16_t *buf;
    uint32_t len;
    uint32_t idx;
} allpass_t;

static inline float clamp_f1(float v)
{
    if (v >  0.99f) return  0.99f;
    if (v < -0.99f) return -0.99f;
    return v;
}

static inline float comb_run(comb_t *c, float x, float decay, float damp)
{
    float out = (float)c->buf[c->idx] * (1.0f / 32768.0f);
    c->lpf = out * (1.0f - damp) + c->lpf * damp;
    c->buf[c->idx] = (int16_t)(clamp_f1(x + c->lpf * decay) * 32767.0f);
    if (++c->idx >= c->len) c->idx = 0U;
    return out;
}

static inline float allpass_run(allpass_t *ap, float x)
{
    float bufout = (float)ap->buf[ap->idx] * (1.0f / 32768.0f);
    float y = -x + bufout;
    ap->buf[ap->idx] = (int16_t)(clamp_f1(x + bufout * 0.5f) * 32767.0f);
    if (++ap->idx >= ap->len) ap->idx = 0U;
    return y;
}

/* ==================== BANG 8 CHE DO VANG KIEU XOX K10 ==================== */
typedef struct {
    const char *name;
    float hpf_fc;
    float demud_db;
    float bass_db;
    float mid_db;
    float treble_db;
    float comp_makeup;
    float echo_wet;
    float echo_fb;
    uint16_t echo_ms;
    float rvb_wet;
    float rvb_decay;
    float rvb_damp;
} mode_preset_t;

static const mode_preset_t s_mode_table[VOCAL_MODE_COUNT] = {
    /*                     name,                  hpf,   demud,  bass,   mid,   treb, makeup, eWet,  eFb,  eMs, rWet,  rDec,  rDamp */
    [VOCAL_MODE_DRY]        = { "DRY (Giong moc)",     100.f, -2.5f, -1.0f, +3.0f, +1.5f, 1.45f, 0.00f, 0.00f, 120, 0.00f, 0.00f, 0.40f },
    [VOCAL_MODE_STUDIO]     = { "STUDIO (Phong thu)",   95.f, -2.0f, +0.5f, +2.5f, +2.0f, 1.50f, 0.08f, 0.15f, 120, 0.16f, 0.62f, 0.35f },
    [VOCAL_MODE_POP]        = { "POP (Nhac tre)",       95.f, -2.0f, +0.5f, +3.0f, +2.5f, 1.50f, 0.22f, 0.30f, 165, 0.26f, 0.74f, 0.38f },
    [VOCAL_MODE_BOLERO]     = { "BOLERO (Nhac vang)",   90.f, -2.0f, +1.5f, +2.5f, +2.5f, 1.55f, 0.42f, 0.48f, 215, 0.28f, 0.80f, 0.42f },
    [VOCAL_MODE_KTV]        = { "KTV (Phong hat)",      90.f, -2.0f, +1.5f, +2.0f, +2.0f, 1.55f, 0.38f, 0.42f, 195, 0.36f, 0.82f, 0.45f },
    [VOCAL_MODE_HALL]       = { "HALL (Hoi truong)",    90.f, -1.5f, +1.0f, +2.0f, +2.5f, 1.50f, 0.20f, 0.30f, 210, 0.48f, 0.87f, 0.30f },
    [VOCAL_MODE_ECHO_HEAVY] = { "ECHO+ (Nhai day)",     90.f, -2.0f, +1.5f, +2.5f, +2.0f, 1.55f, 0.55f, 0.62f, 220, 0.22f, 0.76f, 0.45f },
    [VOCAL_MODE_MC_LIVE]    = { "MC LIVE (Noi ro)",    110.f, -3.0f, -1.0f, +4.0f, +2.0f, 1.60f, 0.00f, 0.00f, 120, 0.10f, 0.55f, 0.40f },
};

/* ==================== TRANG THAI DSP ==================== */
static float s_fs = 48000.0f;
static vocal_mode_t s_cur_mode = VOCAL_MODE_BOLERO;
static vocal_dsp_params_t s_params;

static biquad_t s_hpf, s_eq_demud, s_eq_bass, s_eq_mid, s_eq_treble, s_lpf_hiss;

static float s_ng_env = 0.0f, s_ng_gain = 0.025f;
static uint32_t s_ng_hold_cnt = 0U, s_ng_hold_samples = 5760U;
static bool s_ng_open = false;

static float s_comp_env = 0.0f;

static int16_t s_echo_buf[DSP_MAX_ECHO_SAMPLES];
static uint32_t s_echo_len = DSP_MAX_ECHO_SAMPLES;
static uint32_t s_echo_idx = 0U;
static float s_echo_lpf = 0.0f;

static int16_t s_rvb_c0[RVB_COMB0_LEN], s_rvb_c1[RVB_COMB1_LEN];
static int16_t s_rvb_c2[RVB_COMB2_LEN], s_rvb_c3[RVB_COMB3_LEN];
static int16_t s_rvb_ap0[RVB_AP0_LEN],  s_rvb_ap1[RVB_AP1_LEN];

static comb_t s_combs[4];
static allpass_t s_aps[2];

/* ==================== PUBLIC API ==================== */

void vocal_dsp_init(uint32_t sample_rate)
{
    s_fs = (sample_rate > 0U) ? (float)sample_rate : 48000.0f;

    memset(&s_hpf, 0, sizeof(s_hpf));
    memset(&s_eq_demud, 0, sizeof(s_eq_demud));
    memset(&s_eq_bass, 0, sizeof(s_eq_bass));
    memset(&s_eq_mid, 0, sizeof(s_eq_mid));
    memset(&s_eq_treble, 0, sizeof(s_eq_treble));
    memset(&s_lpf_hiss, 0, sizeof(s_lpf_hiss));
    memset(s_echo_buf, 0, sizeof(s_echo_buf));
    memset(s_rvb_c0, 0, sizeof(s_rvb_c0));
    memset(s_rvb_c1, 0, sizeof(s_rvb_c1));
    memset(s_rvb_c2, 0, sizeof(s_rvb_c2));
    memset(s_rvb_c3, 0, sizeof(s_rvb_c3));
    memset(s_rvb_ap0, 0, sizeof(s_rvb_ap0));
    memset(s_rvb_ap1, 0, sizeof(s_rvb_ap1));

    s_combs[0] = (comb_t){ s_rvb_c0, RVB_COMB0_LEN, 0U, 0.0f };
    s_combs[1] = (comb_t){ s_rvb_c1, RVB_COMB1_LEN, 0U, 0.0f };
    s_combs[2] = (comb_t){ s_rvb_c2, RVB_COMB2_LEN, 0U, 0.0f };
    s_combs[3] = (comb_t){ s_rvb_c3, RVB_COMB3_LEN, 0U, 0.0f };
    s_aps[0]   = (allpass_t){ s_rvb_ap0, RVB_AP0_LEN, 0U };
    s_aps[1]   = (allpass_t){ s_rvb_ap1, RVB_AP1_LEN, 0U };

    s_ng_env = 0.0f;
    s_ng_gain = 0.025f;
    s_ng_hold_cnt = 0U;
    s_ng_hold_samples = (uint32_t)(s_fs * 0.14f);
    s_ng_open = false;
    s_comp_env = 0.0f;
    s_echo_idx = 0U;
    s_echo_lpf = 0.0f;

    s_params.gate_enable       = true;
    s_params.gate_open_thresh  = 0.011f;
    s_params.gate_close_thresh = 0.005f;
    s_params.comp_enable       = true;

    float lpf_fc = (s_fs >= 32000.0f) ? 13000.0f : (s_fs * 0.42f);
    biquad_calc_lpf(&s_lpf_hiss, s_fs, lpf_fc, 0.707f);

    vocal_dsp_set_mode(VOCAL_MODE_BOLERO);
}

void vocal_dsp_set_mode(vocal_mode_t mode)
{
    if (mode >= VOCAL_MODE_COUNT) {
        mode = VOCAL_MODE_BOLERO;
    }
    s_cur_mode = mode;
    const mode_preset_t *p = &s_mode_table[mode];

    s_params.hpf_fc      = p->hpf_fc;
    s_params.demud_db    = p->demud_db;
    s_params.comp_makeup = p->comp_makeup;

    biquad_calc_hpf(&s_hpf, s_fs, p->hpf_fc, 0.707f);
    biquad_calc_peaking(&s_eq_demud, s_fs, 280.0f, 1.2f, p->demud_db);
    vocal_dsp_set_eq(p->bass_db, p->mid_db, p->treble_db);
    vocal_dsp_set_echo(p->echo_wet, p->echo_fb, p->echo_ms);
    vocal_dsp_set_reverb(p->rvb_wet, p->rvb_decay, p->rvb_damp);
}

vocal_mode_t vocal_dsp_next_mode(void)
{
    vocal_mode_t next = (vocal_mode_t)((s_cur_mode + 1) % VOCAL_MODE_COUNT);
    vocal_dsp_set_mode(next);
    return next;
}

vocal_mode_t vocal_dsp_get_mode(void)
{
    return s_cur_mode;
}

const char *vocal_dsp_get_mode_name(vocal_mode_t mode)
{
    if (mode >= VOCAL_MODE_COUNT) {
        return "UNKNOWN";
    }
    return s_mode_table[mode].name;
}

void vocal_dsp_set_eq(float bass_db, float mid_db, float treble_db)
{
    if (bass_db < -12.0f)   bass_db = -12.0f;
    if (bass_db >  12.0f)   bass_db =  12.0f;
    if (mid_db < -12.0f)    mid_db = -12.0f;
    if (mid_db >  12.0f)    mid_db =  12.0f;
    if (treble_db < -12.0f) treble_db = -12.0f;
    if (treble_db >  12.0f) treble_db =  12.0f;

    s_params.eq_bass_db   = bass_db;
    s_params.eq_mid_db    = mid_db;
    s_params.eq_treble_db = treble_db;

    biquad_calc_low_shelf(&s_eq_bass, s_fs, 180.0f, bass_db);
    biquad_calc_peaking(&s_eq_mid, s_fs, 3000.0f, 1.0f, mid_db);

    float treb_fc = (s_fs >= 24000.0f) ? 8500.0f : (s_fs * 0.35f);
    biquad_calc_high_shelf(&s_eq_treble, s_fs, treb_fc, treble_db);
}

void vocal_dsp_set_echo(float wet_0_1, float feedback_0_085, uint16_t delay_ms)
{
    if (wet_0_1 < 0.0f) wet_0_1 = 0.0f;
    if (wet_0_1 > 1.0f) wet_0_1 = 1.0f;
    if (feedback_0_085 < 0.0f)  feedback_0_085 = 0.0f;
    if (feedback_0_085 > 0.85f) feedback_0_085 = 0.85f;
    if (delay_ms < 40U)  delay_ms = 40U;
    if (delay_ms > 220U) delay_ms = 220U;

    s_params.echo_wet      = wet_0_1;
    s_params.echo_feedback = feedback_0_085;
    s_params.echo_delay_ms = delay_ms;

    uint32_t len = (uint32_t)((s_fs * (float)delay_ms) / 1000.0f);
    if (len > DSP_MAX_ECHO_SAMPLES) len = DSP_MAX_ECHO_SAMPLES;
    if (len < 64U) len = 64U;
    s_echo_len = len;
    if (s_echo_idx >= s_echo_len) s_echo_idx = 0U;
}

void vocal_dsp_set_reverb(float wet_0_1, float decay_0_088, float damp_01_07)
{
    if (wet_0_1 < 0.0f) wet_0_1 = 0.0f;
    if (wet_0_1 > 1.0f) wet_0_1 = 1.0f;
    if (decay_0_088 < 0.0f)  decay_0_088 = 0.0f;
    if (decay_0_088 > 0.88f) decay_0_088 = 0.88f;
    if (damp_01_07 < 0.1f) damp_01_07 = 0.1f;
    if (damp_01_07 > 0.7f) damp_01_07 = 0.7f;

    s_params.reverb_wet   = wet_0_1;
    s_params.reverb_decay = decay_0_088;
    s_params.reverb_damp  = damp_01_07;
}

void vocal_dsp_set_gate(bool enable, float open_thresh, float close_thresh)
{
    s_params.gate_enable       = enable;
    s_params.gate_open_thresh  = open_thresh;
    s_params.gate_close_thresh = close_thresh;
}

int16_t vocal_dsp_process_sample(int16_t input)
{
    float x = (float)input * (1.0f / 32768.0f);

    /* 1. High-Pass cat u / gio */
    x = biquad_run(&s_hpf, x);

    /* 2. Smooth Noise Gate */
    if (s_params.gate_enable) {
        float mag = fabsf(x);
        if (mag > s_ng_env) s_ng_env += 0.02f * (mag - s_ng_env);
        else                s_ng_env += 0.0008f * (mag - s_ng_env);

        if (s_ng_env >= s_params.gate_open_thresh) {
            s_ng_open = true;
            s_ng_hold_cnt = s_ng_hold_samples;
        } else if (s_ng_env < s_params.gate_close_thresh) {
            if (s_ng_hold_cnt > 0U) --s_ng_hold_cnt;
            else                    s_ng_open = false;
        }

        if (s_ng_open) {
            s_ng_gain += 0.008f;
            if (s_ng_gain > 1.0f) s_ng_gain = 1.0f;
        } else {
            s_ng_gain -= 0.0002f;
            if (s_ng_gain < 0.025f) s_ng_gain = 0.025f;
        }
        x *= s_ng_gain;
    }

    /* 3. Vocal EQ */
    x = biquad_run(&s_eq_demud, x);
    x = biquad_run(&s_eq_bass, x);
    x = biquad_run(&s_eq_mid, x);
    x = biquad_run(&s_eq_treble, x);
    x = biquad_run(&s_lpf_hiss, x);

    /* 4. Soft Compressor + Make-up Gain */
    if (s_params.comp_enable) {
        float mag = fabsf(x);
        if (mag > s_comp_env) s_comp_env += 0.01f * (mag - s_comp_env);
        else                  s_comp_env += 0.0005f * (mag - s_comp_env);

        const float thresh = 0.16f;
        float comp_gain = 1.0f;
        if (s_comp_env > thresh) {
            float target = thresh + (s_comp_env - thresh) * 0.33f;
            comp_gain = target / s_comp_env;
        }
        x *= comp_gain * s_params.comp_makeup;
    }

    float dry = x;
    float fx_sum = 0.0f;

    /* 5A. Echo (co LPF ~3.2 kHz lam am duoi vang) */
    if (s_params.echo_wet > 0.001f) {
        float delayed = (float)s_echo_buf[s_echo_idx] * (1.0f / 32768.0f);
        s_echo_lpf = 0.32f * delayed + 0.68f * s_echo_lpf;
        s_echo_buf[s_echo_idx] = (int16_t)(clamp_f1(dry + s_echo_lpf * s_params.echo_feedback) * 32767.0f);
        if (++s_echo_idx >= s_echo_len) s_echo_idx = 0U;
        fx_sum += s_echo_lpf * s_params.echo_wet;
    }

    /* 5B. Schroeder / Freeverb Reverb (4 Comb + 2 All-Pass) */
    if (s_params.reverb_wet > 0.001f) {
        float rvb_in = dry * 0.25f;
        float csum = comb_run(&s_combs[0], rvb_in, s_params.reverb_decay, s_params.reverb_damp)
                   + comb_run(&s_combs[1], rvb_in, s_params.reverb_decay, s_params.reverb_damp)
                   + comb_run(&s_combs[2], rvb_in, s_params.reverb_decay, s_params.reverb_damp)
                   + comb_run(&s_combs[3], rvb_in, s_params.reverb_decay, s_params.reverb_damp);
        float rvb_out = allpass_run(&s_aps[1], allpass_run(&s_aps[0], csum));
        fx_sum += rvb_out * s_params.reverb_wet;
    }

    float y = dry + fx_sum;

    /* 6. Soft Limiter */
    if (y > 0.94f) {
        y = 0.94f + 0.06f * tanhf((y - 0.94f) * 10.0f);
    } else if (y < -0.94f) {
        y = -0.94f + 0.06f * tanhf((y + 0.94f) * 10.0f);
    }

    int32_t out = (int32_t)(y * 32767.0f);
    if (out > INT16_MAX) out = INT16_MAX;
    if (out < INT16_MIN) out = INT16_MIN;
    return (int16_t)out;
}

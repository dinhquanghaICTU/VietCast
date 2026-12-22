#include "audio_app.h"

#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "WM8978.h"
#include "dma_manager.h"
#include "led.h"
#include "main.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "uart_debug.h"
#include "vocal_dsp.h"

#define AUDIO_APP_SAMPLE_RATE   WM8978_SAMPLE_RATE_48K
#define AUDIO_APP_BUF_SAMPLES   256U    /* 64 stereo frames/half (~1.33 ms @ 48 kHz) */
#define AUDIO_CMD_QUEUE_LEN     16U

/* Cau hinh FreeRTOS Task (Priority 1..6; Audio DMA ISR nam o IRQ Prio 4 > RTOS) */
#define TASK_SM_PRIO            4
#define TASK_SM_STACK           512     /* 2048 bytes */

#define TASK_CTRL_PRIO          3
#define TASK_CTRL_STACK         384     /* 1536 bytes */

#define TASK_MON_PRIO           1
#define TASK_MON_STACK          512     /* 2048 bytes */

static audio_app_t   g_app;
static QueueHandle_t s_cmd_queue = NULL;

static int16_t s_rx_pcm[AUDIO_APP_BUF_SAMPLES];
static int16_t s_tx_pcm[AUDIO_APP_BUF_SAMPLES];

static volatile bool     s_audio_output_en = false;
static int32_t           s_fade_q15 = 0;
static volatile uint64_t s_sum_abs = 0U;
static volatile uint32_t s_peak = 0U;
static volatile uint32_t s_frames = 0U;

/* ==================== PHAN CUNG NUT NHAN KEY (PA0) ==================== */

static void key_button_init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_AHB1PeriphClockCmd(KEY_RCC_CLK, ENABLE);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin  = KEY_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IN;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(KEY_PORT, &gpio);
}

/* ==================== AUDIO DSP CALLBACK (DMA ISR PRIO 4) ==================== */

static inline int16_t clamp_pcm(int32_t v)
{
    if (v > INT16_MAX) return INT16_MAX;
    if (v < INT16_MIN) return INT16_MIN;
    return (int16_t)v;
}

/* Chay trong ngat DMA1_Stream0 (Priority 4): TUYET DOI KHONG goi ham FreeRTOS! */
static void audio_dsp_callback(int16_t *rx_half, int16_t *tx_half, uint32_t sample_count)
{
    uint64_t local_sum = 0U;
    uint32_t local_peak = 0U;

    for (uint32_t i = 0U; i < sample_count; i += 2U) {
        int32_t mono = ((int32_t)rx_half[i] + (int32_t)rx_half[i + 1U]) / 2;

        uint32_t mag = (uint32_t)(mono < 0 ? -mono : mono);
        local_sum += mag;
        if (mag > local_peak) {
            local_peak = mag;
        }

        if (!s_audio_output_en) {
            s_fade_q15 = 0;
            mono = 0;
        } else {
            mono = vocal_dsp_process_sample((int16_t)mono);
            if (s_fade_q15 < 32768) {
                s_fade_q15 += 16;
            }
            mono = (mono * s_fade_q15) / 32768;
        }

        int16_t out = clamp_pcm(mono);
        tx_half[i]      = out;
        tx_half[i + 1U] = out;
    }

    s_sum_abs += local_sum;
    if (local_peak > s_peak) {
        s_peak = local_peak;
    }
    s_frames += sample_count / 2U;
}

/* ==================== STATE MACHINE HELPERS ==================== */

static const char *state_name(audio_state_t st)
{
    switch (st) {
    case AUDIO_STATE_INIT:    return "INIT";
    case AUDIO_STATE_WARMUP:  return "WARMUP";
    case AUDIO_STATE_KARAOKE: return "KARAOKE";
    case AUDIO_STATE_MEETING: return "MEETING";
    case AUDIO_STATE_MUTE:    return "MUTE";
    case AUDIO_STATE_ERROR:   return "ERROR";
    default:                  return "UNKNOWN";
    }
}

static void on_state_enter(audio_state_t st)
{
    char msg[96];
    snprintf(msg, sizeof(msg), "[RTOS-SM] State -> %s\r\n", state_name(st));
    uart_debug_sendstring(msg);

    switch (st) {
    case AUDIO_STATE_KARAOKE:
        vocal_dsp_set_mode(VOCAL_MODE_BOLERO);
        s_audio_output_en = true;
        wm8978_set_aux_mix(g_app.music_enable, 5U);
        wm8978_set_linein(g_app.music_enable, 4U);
        wm8978_set_mute(false);
        break;

    case AUDIO_STATE_MEETING:
        vocal_dsp_set_mode(VOCAL_MODE_DRY);
        s_audio_output_en = true;
        wm8978_set_aux_mix(false, 0U);
        wm8978_set_linein(false, 0U);
        wm8978_set_mute(false);
        break;

    case AUDIO_STATE_MUTE:
        s_audio_output_en = false;
        wm8978_set_mute(true);
        break;

    case AUDIO_STATE_ERROR:
        s_audio_output_en = false;
        dma_audio_stop();
        wm8978_audio_stop();
        wm8978_set_mute(true);
        break;

    default:
        break;
    }
}

static void handle_command(const audio_cmd_t *cmd)
{
    switch (cmd->type) {
    case AUDIO_CMD_SET_STATE:
        g_app.next_state = (audio_state_t)cmd->p1;
        break;

    case AUDIO_CMD_CYCLE_MODE: {
        vocal_mode_t m = vocal_dsp_next_mode();
        char msg[96];
        snprintf(msg, sizeof(msg), "[DSP] Mode %d/%d -> %s\r\n",
                 (int)m, (int)VOCAL_MODE_COUNT - 1, vocal_dsp_get_mode_name(m));
        uart_debug_sendstring(msg);
        break;
    }

    case AUDIO_CMD_SET_DSP_MODE: {
        vocal_mode_t m = (vocal_mode_t)cmd->p1;
        vocal_dsp_set_mode(m);
        char msg[96];
        snprintf(msg, sizeof(msg), "[DSP] Mode %d/%d -> %s\r\n",
                 (int)vocal_dsp_get_mode(), (int)VOCAL_MODE_COUNT - 1,
                 vocal_dsp_get_mode_name(vocal_dsp_get_mode()));
        uart_debug_sendstring(msg);
        break;
    }

    case AUDIO_CMD_SET_MIC_GAIN:
        g_app.mic_gain = (uint8_t)cmd->p1;
        wm8978_set_mic_gain(g_app.mic_gain, cmd->p2 != 0U);
        break;

    case AUDIO_CMD_SET_HP_VOL:
        g_app.hp_volume = (uint8_t)cmd->p1;
        wm8978_set_hp_volume(g_app.hp_volume);
        break;

    case AUDIO_CMD_SET_ECHO:
        vocal_dsp_set_echo(cmd->f1, cmd->f2, (uint16_t)cmd->p1);
        break;

    case AUDIO_CMD_SET_REVERB:
        vocal_dsp_set_reverb(cmd->f1, cmd->f2, cmd->f3 > 0.05f ? cmd->f3 : 0.40f);
        break;

    case AUDIO_CMD_SET_EQ:
        vocal_dsp_set_eq(cmd->f1, cmd->f2, cmd->f3);
        break;

    case AUDIO_CMD_FAULT:
        g_app.last_fault = cmd->p1;
        g_app.next_state = AUDIO_STATE_ERROR;
        break;

    default:
        break;
    }
}

/* ==================== TASK 1: STATE MACHINE (PRIO 4) ==================== */

static void audio_sm_task(void *arg)
{
    (void)arg;
    TickType_t state_enter_tick = xTaskGetTickCount();
    audio_cmd_t cmd;

    for (;;) {
        /* Nhan lenh tu Queue (doi toi da 20ms de nhung CPU cho task khac) */
        if (xQueueReceive(s_cmd_queue, &cmd, pdMS_TO_TICKS(20)) == pdPASS) {
            handle_command(&cmd);
        }

        if (g_app.state != g_app.next_state) {
            g_app.state = g_app.next_state;
            state_enter_tick = xTaskGetTickCount();
            on_state_enter(g_app.state);
        }

        switch (g_app.state) {
        case AUDIO_STATE_INIT:
            s_audio_output_en = false;
            if (!wm8978_init(g_app.sample_rate)) {
                uart_debug_sendstring("[LOI] Khong thay WM8978 tren I2C1 (PB6/PB7)!\r\n");
                g_app.next_state = AUDIO_STATE_ERROR;
                break;
            }
            vocal_dsp_init(g_app.sample_rate);
            if (!dma_audio_init(s_rx_pcm, s_tx_pcm, AUDIO_APP_BUF_SAMPLES, audio_dsp_callback)) {
                uart_debug_sendstring("[LOI] Khoi tao DMA Audio that bai!\r\n");
                g_app.next_state = AUDIO_STATE_ERROR;
                break;
            }
            dma_audio_start();
            wm8978_audio_start();
            wm8978_set_mic_gain(g_app.mic_gain, true);
            wm8978_set_hp_volume(g_app.hp_volume);
            g_app.next_state = AUDIO_STATE_WARMUP;
            break;

        case AUDIO_STATE_WARMUP:
            if ((xTaskGetTickCount() - state_enter_tick) >= pdMS_TO_TICKS(300)) {
                g_app.next_state = AUDIO_STATE_KARAOKE;
            }
            break;

        case AUDIO_STATE_KARAOKE:
        case AUDIO_STATE_MEETING:
        case AUDIO_STATE_MUTE:
            break;

        case AUDIO_STATE_ERROR:
            if ((xTaskGetTickCount() - state_enter_tick) >= pdMS_TO_TICKS(3000)) {
                uart_debug_sendstring("[RTOS-SM] Thu khoi dong lai WM8978 + DMA...\r\n");
                g_app.next_state = AUDIO_STATE_INIT;
            }
            break;

        default:
            g_app.next_state = AUDIO_STATE_ERROR;
            break;
        }
    }
}

/* ==================== TASK 2: DIEU KHIEN NUT / BIEN TRO (PRIO 3) ==================== */

static void control_task(void *arg)
{
    (void)arg;
    key_button_init();

    bool prev_pressed = false;
    uint8_t stable_cnt = 0U;

    for (;;) {
        bool raw = (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET);
        if (raw != prev_pressed) {
            if (++stable_cnt >= 2U) { /* Debounce 40 ms (2 x 20 ms) */
                prev_pressed = raw;
                stable_cnt = 0U;
                if (prev_pressed) {
                    audio_cmd_t cmd = { .type = AUDIO_CMD_CYCLE_MODE };
                    audio_app_send_cmd(&cmd);
                }
            }
        } else {
            stable_cnt = 0U;
        }

        /* TODO: Sau nay doc mang knob_adc[] (DMA2_Stream0) va day lenh vao s_cmd_queue tai day */

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ==================== TASK 3: GIAM SAT HE THONG & LOG (PRIO 1) ==================== */

static void monitor_task(void *arg)
{
    (void)arg;
    uint32_t tick_100ms = 0U;

    for (;;) {
        audio_state_t st = g_app.state;

        /* 1. Nhay LED nhanh 100ms khi ERROR, cham 500ms khi binh thuong */
        if (st == AUDIO_STATE_ERROR) {
            if (led_is_on()) led_off(); else led_on();
        } else if ((tick_100ms % 5U) == 0U) {
            if (led_is_on()) led_off(); else led_on();
        }

        /* 2. Kiem tra loi DMA lien tuc moi 100ms */
        if (st == AUDIO_STATE_KARAOKE || st == AUDIO_STATE_MEETING || st == AUDIO_STATE_MUTE) {
            uint32_t fault = dma_audio_get_fault();
            if (fault != DMA_AUDIO_FAULT_NONE) {
                audio_cmd_t cmd = { .type = AUDIO_CMD_FAULT, .p1 = fault };
                audio_app_send_cmd(&cmd);
            }
        }

        /* 3. In thong ke am thanh + FreeRTOS Heap moi 1 giay */
        if (++tick_100ms >= 10U) {
            tick_100ms = 0U;

            if (st == AUDIO_STATE_KARAOKE || st == AUDIO_STATE_MEETING || st == AUDIO_STATE_MUTE) {
                uint32_t primask = __get_PRIMASK();
                __disable_irq();
                uint64_t sum = s_sum_abs;
                uint32_t pk  = s_peak;
                uint32_t frm = s_frames;
                s_sum_abs = 0U;
                s_peak = 0U;
                s_frames = 0U;
                __set_PRIMASK(primask);

                if (frm == 0U) {
                    audio_cmd_t cmd = { .type = AUDIO_CMD_FAULT, .p1 = 0xFFU };
                    audio_app_send_cmd(&cmd);
                } else {
                    char msg[128];
                    snprintf(msg, sizeof(msg),
                             "[%s | %s] avg=%5lu peak=%5lu | %lu fps | heap=%u B\r\n",
                             state_name(st),
                             vocal_dsp_get_mode_name(vocal_dsp_get_mode()),
                             (unsigned long)(sum / frm),
                             (unsigned long)pk,
                             (unsigned long)frm,
                             (unsigned)xPortGetFreeHeapSize());
                    uart_debug_sendstring(msg);
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}


bool audio_app_start_tasks(void)
{
    memset(&g_app, 0, sizeof(g_app));
    g_app.state        = AUDIO_STATE_INIT;
    g_app.next_state   = AUDIO_STATE_INIT;
    g_app.sample_rate  = AUDIO_APP_SAMPLE_RATE;
    g_app.mic_gain     = 63U;
    g_app.hp_volume    = 63U;
    g_app.music_enable = true;

    s_cmd_queue = xQueueCreate(AUDIO_CMD_QUEUE_LEN, sizeof(audio_cmd_t));
    if (s_cmd_queue == NULL) {
        return false;
    }

    if (xTaskCreate(audio_sm_task, "audio_sm", TASK_SM_STACK, NULL, TASK_SM_PRIO, NULL) != pdPASS) {
        return false;
    }
    if (xTaskCreate(control_task, "control", TASK_CTRL_STACK, NULL, TASK_CTRL_PRIO, NULL) != pdPASS) {
        return false;
    }
    if (xTaskCreate(monitor_task, "monitor", TASK_MON_STACK, NULL, TASK_MON_PRIO, NULL) != pdPASS) {
        return false;
    }

    return true;
}

bool audio_app_send_cmd(const audio_cmd_t *cmd)
{
    if (!cmd || s_cmd_queue == NULL) {
        return false;
    }
    return (xQueueSend(s_cmd_queue, cmd, pdMS_TO_TICKS(10)) == pdPASS);
}

bool audio_app_set_state(audio_state_t next)
{
    audio_cmd_t cmd = { .type = AUDIO_CMD_SET_STATE, .p1 = (uint32_t)next };
    return audio_app_send_cmd(&cmd);
}

audio_state_t audio_app_get_state(void)
{
    return g_app.state;
}

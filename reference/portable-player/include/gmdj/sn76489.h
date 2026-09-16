#ifndef GMDJ_SN76489_H
#define GMDJ_SN76489_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Sega-compatible SN76489 PSG core.
 *
 * gmdj_sn76489_step() advances one divided PSG counter tick (input clock / 16).
 * Register writes use the chip's native latch/data byte protocol. The four
 * channel outputs are returned separately so the renderer can create stems in
 * one pass.
 */
typedef struct gmdj_sn76489 gmdj_sn76489;

typedef struct {
    uint16_t tone_period[3];
    uint16_t tone_counter[3];
    uint16_t noise_lfsr;
    uint16_t noise_counter;
    uint8_t volume[4];
    uint8_t tone_level[3];
    uint8_t noise_control;
    uint8_t noise_level;
    uint8_t noise_polarity;
    uint8_t latched_channel;
    uint8_t latched_volume;
} gmdj_sn76489_state;

size_t gmdj_sn76489_size(void);
gmdj_sn76489 *gmdj_sn76489_init(void *memory, size_t size);
void gmdj_sn76489_reset(gmdj_sn76489 *psg);
void gmdj_sn76489_write(gmdj_sn76489 *psg, uint8_t value);
void gmdj_sn76489_output(const gmdj_sn76489 *psg, int32_t channels[4]);
void gmdj_sn76489_step(gmdj_sn76489 *psg, int32_t channels[4]);
void gmdj_sn76489_get_state(const gmdj_sn76489 *psg,
                            gmdj_sn76489_state *state);

#ifdef __cplusplus
}
#endif

#endif

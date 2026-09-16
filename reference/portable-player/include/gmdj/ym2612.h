#ifndef GMDJ_YM2612_H
#define GMDJ_YM2612_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* One gmdj_ym2612_step() produces one native OPN2 sample (chip clock / 144). */
typedef struct gmdj_ym2612 gmdj_ym2612;

enum gmdj_ym2612_envelope_state {
    GMDJ_YM2612_ATTACK = 0,
    GMDJ_YM2612_DECAY = 1,
    GMDJ_YM2612_SUSTAIN = 2,
    GMDJ_YM2612_RELEASE = 3,
    GMDJ_YM2612_OFF = 4
};

typedef struct {
    uint32_t phase;
    uint32_t phase_increment;
    uint16_t envelope;
    uint16_t effective_envelope;
    uint8_t multiplier;
    uint8_t detune;
    uint8_t total_level;
    uint8_t rate_scale;
    uint8_t attack_rate;
    uint8_t first_decay_rate;
    uint8_t second_decay_rate;
    uint8_t release_rate;
    uint8_t sustain_level;
    uint8_t amplitude_modulation;
    uint8_t ssg_eg;
    uint8_t ssg_inverted;
    uint8_t ssg_holding;
    uint8_t key_on;
    uint8_t envelope_state;
    uint8_t effective_rate;
} gmdj_ym2612_operator_state;

typedef struct {
    uint16_t frequency_number;
    uint8_t block;
    uint8_t algorithm;
    uint8_t feedback;
    uint8_t pan_left;
    uint8_t pan_right;
    uint8_t ams;
    uint8_t fms;
    gmdj_ym2612_operator_state operators[4];
} gmdj_ym2612_channel_state;

typedef struct {
    gmdj_ym2612_channel_state channels[6];
    uint8_t lfo;
    uint8_t mode;
    uint8_t dac_enabled;
    uint8_t dac_data;
    uint8_t status;
    uint8_t lfo_phase;
    uint16_t timer_a_value;
    uint8_t timer_b_value;
    uint32_t envelope_counter;
} gmdj_ym2612_state;

size_t gmdj_ym2612_size(void);
gmdj_ym2612 *gmdj_ym2612_init(void *memory, size_t size);
void gmdj_ym2612_reset(gmdj_ym2612 *ym);
void gmdj_ym2612_write(gmdj_ym2612 *ym, uint8_t port,
                       uint8_t address, uint8_t value);
uint8_t gmdj_ym2612_status(const gmdj_ym2612 *ym);
void gmdj_ym2612_step(gmdj_ym2612 *ym, int32_t channels[6],
                      int32_t *left, int32_t *right);
void gmdj_ym2612_get_state(const gmdj_ym2612 *ym,
                           gmdj_ym2612_state *state);

#ifdef __cplusplus
}
#endif

#endif

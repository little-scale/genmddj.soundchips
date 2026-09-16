#include "gmdj/ym2612.h"

#include <string.h>

#include "ym2612_tables.inc"

enum {
    YM_OPERATORS = 4,
    YM_CHANNELS = 6,
    YM_ENV_MAX = 1023,
    YM_PHASE_MODULATION_SHIFT = 1
};

struct ym_operator {
    uint32_t phase;
    uint32_t phase_increment;
    int32_t previous_output[2];
    uint16_t envelope;
    uint16_t sustain_threshold;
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
    uint8_t rate_row;
    uint8_t rate_shift;
};

struct ym_channel {
    struct ym_operator operators[YM_OPERATORS];
    int32_t memory;
    uint16_t frequency_number;
    uint8_t block;
    uint8_t algorithm;
    uint8_t feedback;
    uint8_t pan_left;
    uint8_t pan_right;
    uint8_t ams;
    uint8_t fms;
};

struct gmdj_ym2612 {
    struct ym_channel channels[YM_CHANNELS];
    uint8_t registers[2][256];
    uint8_t frequency_high[2];
    uint8_t special_frequency_high;
    uint16_t special_frequency_number[3];
    uint8_t special_block[3];
    uint8_t lfo;
    uint8_t lfo_phase;
    uint8_t lfo_countdown;
    uint8_t mode;
    uint8_t dac_enabled;
    uint8_t dac_data;
    uint8_t status;
    uint8_t timer_a_low;
    uint8_t timer_b_value;
    uint8_t timer_b_prescaler;
    uint16_t timer_a_value;
    uint16_t timer_a_counter;
    uint16_t timer_b_counter;
    uint8_t csm_key_off_pending;
    uint8_t envelope_subcycle;
    uint32_t envelope_counter;
};

/* Native-output samples per LFO phase step for rates 0..7. */
static const uint8_t lfo_period[8] = {108, 77, 71, 67, 62, 44, 8, 5};

/* Yamaha YM2608 application manual table 2-6. OPN-family detune is a
 * key-code-indexed phase-frequency offset, not a percentage. Each table unit
 * is one OPN frequency quantum (2^12 in this core's 32-bit phase domain). */
static const uint8_t detune_increment[4][32] = {
    {0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
     0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0},
    {0,0,0,0, 1,1,1,1, 1,1,1,1, 2,2,2,2,
     2,3,3,3, 4,4,4,5, 5,6,6,7, 8,8,8,8},
    {1,1,1,1, 2,2,2,2, 2,3,3,3, 4,4,4,5,
     5,6,6,7, 8,8,9,10, 11,12,13,14, 16,16,16,16},
    {2,2,2,2, 2,3,3,3, 4,4,4,5, 5,6,6,7,
     8,8,9,10, 11,12,13,14, 16,17,19,20, 22,22,22,22}
};

/* OPN envelope increment patterns. Rows are selected by effective rate. */
static const uint8_t envelope_increment[19][8] = {
    { 0, 1, 0, 1, 0, 1, 0, 1 },
    { 0, 1, 0, 1, 1, 1, 0, 1 },
    { 0, 1, 1, 1, 0, 1, 1, 1 },
    { 0, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 2, 1, 1, 1, 2 },
    { 1, 2, 1, 2, 1, 2, 1, 2 },
    { 1, 2, 2, 2, 1, 2, 2, 2 },
    { 2, 2, 2, 2, 2, 2, 2, 2 },
    { 2, 2, 2, 4, 2, 2, 2, 4 },
    { 2, 4, 2, 4, 2, 4, 2, 4 },
    { 2, 4, 4, 4, 2, 4, 4, 4 },
    { 4, 4, 4, 4, 4, 4, 4, 4 },
    { 4, 4, 4, 8, 4, 4, 4, 8 },
    { 4, 8, 4, 8, 4, 8, 4, 8 },
    { 4, 8, 8, 8, 4, 8, 8, 8 },
    { 8, 8, 8, 8, 8, 8, 8, 8 },
    {16,16,16,16,16,16,16,16 },
    { 0, 0, 0, 0, 0, 0, 0, 0 }
};

/* Register slot order is 1,3,2,4; synthesis order is logical 1,2,3,4. */
static const uint8_t register_slot_to_logical[4] = {0, 2, 1, 3};

/* Carrier bits in logical synthesis order (operator 1,2,3,4). */
static const uint8_t logical_carrier_mask[8] = {
    0x08, 0x08, 0x08, 0x08, 0x0a, 0x0e, 0x0e, 0x0f
};

static uint8_t frequency_key_code(uint16_t frequency_number, uint8_t block) {
    uint8_t upper = (uint8_t)((frequency_number >> 7) & 15u);
    uint8_t n4 = (uint8_t)((upper >> 3) & 1u);
    uint8_t n3 = n4 != 0u ? (uint8_t)((upper & 7u) != 0u) :
                             (uint8_t)((upper & 7u) == 7u);
    return (uint8_t)((block << 2) | (n4 << 1) | n3);
}

static void set_envelope_state(struct ym_operator *op, uint8_t state,
                               uint8_t key_code) {
    uint8_t register_rate;
    uint8_t rate;
    uint8_t rate_set;

    op->envelope_state = state;
    if (state == GMDJ_YM2612_ATTACK) {
        register_rate = op->attack_rate;
    } else if (state == GMDJ_YM2612_DECAY) {
        register_rate = op->first_decay_rate;
    } else if (state == GMDJ_YM2612_SUSTAIN) {
        register_rate = op->second_decay_rate;
    } else if (state == GMDJ_YM2612_RELEASE) {
        register_rate = (uint8_t)(op->release_rate * 2u + 1u);
    } else {
        op->effective_rate = 0u;
        op->rate_row = 18u;
        op->rate_shift = 0u;
        return;
    }

    if (register_rate == 0u) {
        op->effective_rate = 0u;
        op->rate_row = 18u;
        op->rate_shift = 0u;
        return;
    }
    rate = (uint8_t)(register_rate * 2u +
                     (key_code >> (3u - op->rate_scale)));
    if (rate > 63u) {
        rate = 63u;
    }
    op->effective_rate = rate;
    rate_set = (uint8_t)(rate >> 2);
    if (rate_set <= 11u) {
        op->rate_row = (uint8_t)(rate & 3u);
        op->rate_shift = (uint8_t)(11u - rate_set);
    } else if (rate_set == 12u) {
        op->rate_row = (uint8_t)(4u + (rate & 3u));
        op->rate_shift = 0u;
    } else if (rate_set == 13u) {
        op->rate_row = (uint8_t)(8u + (rate & 3u));
        op->rate_shift = 0u;
    } else if (rate_set == 14u) {
        op->rate_row = (uint8_t)(12u + (rate & 3u));
        op->rate_shift = 0u;
    } else {
        op->rate_row = state == GMDJ_YM2612_ATTACK && rate >= 62u ?
            18u : 16u;
        op->rate_shift = 0u;
    }
}

static uint32_t phase_increment_for(const struct ym_operator *op,
                                    uint16_t frequency_number,
                                    uint8_t block, uint8_t fms,
                                    uint8_t lfo_phase, uint8_t lfo_enabled) {
    uint32_t doubled_fnum = (uint32_t)frequency_number << 1;
    uint32_t base_frequency;
    uint32_t increment;
    uint32_t detune;
    uint8_t key_code;
    if (lfo_enabled != 0u && fms != 0u) {
        uint8_t pm_phase = (uint8_t)(lfo_phase >> 2);
        uint8_t level = (uint8_t)(pm_phase & 15u);
        uint32_t fnum_high = frequency_number >> 4;
        uint32_t modulation;
        if ((level & 8u) != 0u) {
            level ^= 15u;
        }
        modulation = ym_lfo_pm[((uint32_t)fms * 8u + level) * 128u +
                               fnum_high];
        if ((pm_phase & 16u) != 0u) {
            doubled_fnum = (doubled_fnum - modulation) & 0x0fffu;
        } else {
            doubled_fnum = (doubled_fnum + modulation) & 0x0fffu;
        }
    }
    base_frequency = (doubled_fnum << block) >> 2;
    key_code = frequency_key_code(frequency_number, block);
    detune = detune_increment[op->detune & 3u][key_code];
    if ((op->detune & 4u) != 0u) {
        base_frequency -= detune;
    } else {
        base_frequency += detune;
    }
    base_frequency &= 0x1ffffu;
    if (op->multiplier == 0u) {
        increment = base_frequency >> 1;
    } else {
        increment = base_frequency * op->multiplier;
    }
    return (increment & 0x0fffffu) << 12;
}

static void refresh_phase_increment(struct ym_operator *op,
                                    uint16_t frequency_number,
                                    uint8_t block) {
    op->phase_increment = phase_increment_for(op, frequency_number, block,
                                              0u, 0u, 0u);
}

static void operator_frequency(const gmdj_ym2612 *ym, size_t channel_index,
                               size_t operator_index, uint16_t *frequency_number,
                               uint8_t *block) {
    static const uint8_t special_map[3] = {1, 2, 0};
    const struct ym_channel *channel = &ym->channels[channel_index];
    *frequency_number = channel->frequency_number;
    *block = channel->block;
    if (channel_index == 2u && operator_index < 3u &&
        (ym->mode & 0xc0u) != 0u) {
        uint8_t special = special_map[operator_index];
        *frequency_number = ym->special_frequency_number[special];
        *block = ym->special_block[special];
    }
}

static uint8_t current_operator_key_code(const gmdj_ym2612 *ym,
                                         const struct ym_channel *channel,
                                         const struct ym_operator *op) {
    size_t channel_index = (size_t)(channel - ym->channels);
    size_t operator_index = (size_t)(op - channel->operators);
    uint16_t frequency_number;
    uint8_t block;
    operator_frequency(ym, channel_index, operator_index, &frequency_number,
                       &block);
    return frequency_key_code(frequency_number, block);
}

static void refresh_channel(gmdj_ym2612 *ym, size_t channel_index) {
    struct ym_channel *channel = &ym->channels[channel_index];
    size_t index;
    for (index = 0; index < YM_OPERATORS; ++index) {
        struct ym_operator *op = &channel->operators[index];
        uint16_t frequency_number;
        uint8_t block;
        operator_frequency(ym, channel_index, index, &frequency_number, &block);
        refresh_phase_increment(op, frequency_number, block);
        set_envelope_state(op, op->envelope_state,
                           frequency_key_code(frequency_number, block));
    }
}

static void envelope_step(struct ym_operator *op, uint32_t counter,
                          uint8_t key_code) {
    uint8_t increment;
    uint8_t ssg_enabled;
    uint32_t mask;
    if (op->envelope_state == GMDJ_YM2612_OFF || op->effective_rate == 0u ||
        op->ssg_holding != 0u) {
        return;
    }
    mask = op->rate_shift == 0u ? 0u : ((uint32_t)1u << op->rate_shift) - 1u;
    if ((counter & mask) != 0u) {
        return;
    }
    increment = envelope_increment[op->rate_row]
                                  [(counter >> op->rate_shift) & 7u];
    if (op->envelope_state == GMDJ_YM2612_ATTACK) {
        int32_t envelope = op->envelope;
        envelope += ((~envelope) * increment) >> 4;
        if (envelope <= 0) {
            op->envelope = 0u;
            set_envelope_state(op,
                               op->sustain_threshold == 0u ?
                               GMDJ_YM2612_SUSTAIN : GMDJ_YM2612_DECAY,
                               key_code);
        } else {
            op->envelope = (uint16_t)envelope;
        }
        return;
    }

    ssg_enabled = (uint8_t)((op->ssg_eg & 8u) != 0u);
    if (ssg_enabled != 0u) {
        increment = (uint8_t)(increment * 4u);
        if (op->envelope < 512u) {
            op->envelope = (uint16_t)(op->envelope + increment);
        }
        if (op->envelope_state == GMDJ_YM2612_RELEASE &&
            op->envelope >= 512u) {
            op->envelope = YM_ENV_MAX;
            set_envelope_state(op, GMDJ_YM2612_OFF, key_code);
            return;
        }
    } else {
        if ((uint32_t)op->envelope + increment >= YM_ENV_MAX) {
            op->envelope = YM_ENV_MAX;
            if (op->envelope_state == GMDJ_YM2612_RELEASE) {
                set_envelope_state(op, GMDJ_YM2612_OFF, key_code);
            }
        } else {
            op->envelope = (uint16_t)(op->envelope + increment);
        }
    }
    if (op->envelope_state == GMDJ_YM2612_DECAY &&
        op->envelope >= op->sustain_threshold) {
        set_envelope_state(op, GMDJ_YM2612_SUSTAIN, key_code);
    }
}

static uint16_t effective_envelope(const struct ym_operator *op) {
    if ((op->ssg_eg & 8u) != 0u &&
        op->envelope_state != GMDJ_YM2612_RELEASE &&
        op->envelope_state != GMDJ_YM2612_OFF) {
        return op->ssg_inverted != 0u ?
            (uint16_t)((512u - op->envelope) & YM_ENV_MAX) : op->envelope;
    }
    return op->envelope;
}

static void restart_envelope(struct ym_operator *op, uint8_t key_code) {
    set_envelope_state(op, GMDJ_YM2612_ATTACK, key_code);
    if (op->effective_rate >= 62u) {
        op->envelope = 0u;
        set_envelope_state(op,
                           op->sustain_threshold == 0u ?
                           GMDJ_YM2612_SUSTAIN : GMDJ_YM2612_DECAY,
                           key_code);
    } else if (op->envelope == 0u) {
        set_envelope_state(op,
                           op->sustain_threshold == 0u ?
                           GMDJ_YM2612_SUSTAIN : GMDJ_YM2612_DECAY,
                           key_code);
    }
}

/* The SSG transition circuit is evaluated before every native sample, not
 * only on an envelope-counter tick. This matters during a slow attack: while
 * attenuation remains above $1FF, alternate shapes can invert on each sample
 * and non-alternate shapes repeatedly reset phase. */
static void update_ssg_envelope(struct ym_operator *op, uint8_t key_code) {
    uint8_t attack_inverted;
    if ((op->ssg_eg & 8u) == 0u || op->envelope < 512u ||
        op->envelope_state == GMDJ_YM2612_RELEASE ||
        op->envelope_state == GMDJ_YM2612_OFF) {
        return;
    }
    attack_inverted = (uint8_t)((op->ssg_eg >> 2) & 1u);
    if ((op->ssg_eg & 1u) != 0u) {
        if ((op->ssg_eg & 2u) != 0u) {
            op->ssg_inverted = (uint8_t)(1u ^ attack_inverted);
        }
        if (op->envelope_state != GMDJ_YM2612_ATTACK) {
            if (op->ssg_inverted == 0u) {
                op->envelope = YM_ENV_MAX;
            }
            op->ssg_holding = 1u;
        }
        return;
    }
    if ((op->ssg_eg & 2u) != 0u) {
        op->ssg_inverted ^= 1u;
    } else {
        op->phase = 0u;
    }
    if (op->envelope_state != GMDJ_YM2612_ATTACK) {
        restart_envelope(op, key_code);
    }
}

static int32_t exponential_output(uint32_t phase, int32_t modulation,
                                  uint16_t envelope, uint8_t total_level,
                                  uint16_t amplitude_modulation) {
    uint32_t index = (phase >> 22) & 0x03ffu;
    uint32_t quarter;
    uint32_t attenuation;
    uint32_t shift;
    int32_t result;
    /* The signed 14-bit operator result enters the ten-bit phase address one
     * bit below its output scale. Spell out an arithmetic right shift so the
     * negative half does not depend on the C implementation. */
    if (modulation < 0) {
        int64_t magnitude = -(int64_t)modulation;
        modulation = -(int32_t)((magnitude +
                    (((int64_t)1 << YM_PHASE_MODULATION_SHIFT) - 1)) >>
                    YM_PHASE_MODULATION_SHIFT);
    } else {
        modulation >>= YM_PHASE_MODULATION_SHIFT;
    }
    index = (index + (uint32_t)modulation) & 0x03ffu;
    quarter = index & 0xffu;
    if ((index & 0x100u) != 0u) {
        quarter = 255u - quarter;
    }
    attenuation = (uint32_t)ym_sin_log[quarter] +
                  (((uint32_t)envelope + amplitude_modulation) << 2) +
                  ((uint32_t)total_level << 5);
    shift = (attenuation & 0x7f00u) >> 8;
    if (shift >= 16u) {
        return 0;
    }
    /* The OPN2 expands to its 14-bit value before applying the integer
     * attenuation shift.  Reversing these operations discards low bits and
     * becomes audibly unstable under strong operator feedback. */
    result = ((ym_exp[(attenuation & 0xffu) ^ 0xffu] + 1024) << 2) >>
             shift;
    return (index & 0x200u) != 0u ? -result : result;
}

static int32_t signed_floor_shift(int64_t value, unsigned shift) {
    if (value < 0) {
        uint64_t magnitude = (uint64_t)(-value);
        return -(int32_t)((magnitude + (((uint64_t)1u << shift) - 1u)) >>
                          shift);
    }
    return (int32_t)((uint64_t)value >> shift);
}

static int32_t quantize_carrier(int32_t output) {
    /* The original YM2612 exposes carrier outputs through a 9-bit DAC. */
    return signed_floor_shift(output, 5u) * 32;
}

static int32_t run_operator(struct ym_operator *op, int32_t modulation,
                            uint32_t phase_increment,
                            uint16_t amplitude_modulation,
                            uint8_t carrier) {
    uint16_t envelope = effective_envelope(op);
    int32_t output;
    if (envelope >= YM_ENV_MAX) {
        output = 0;
    } else {
        output = exponential_output(op->phase, modulation,
                                    envelope, op->total_level,
                                    amplitude_modulation);
    }
    if (carrier != 0u) {
        output = quantize_carrier(output);
    }
    op->phase += phase_increment;
    op->previous_output[1] = op->previous_output[0];
    op->previous_output[0] = output;
    return output;
}

static int32_t clamp_channel_output(int32_t output) {
    if (output > 8191) {
        return 8191;
    }
    if (output < -8192) {
        return -8192;
    }
    return output;
}

static uint8_t lfo_amplitude_triangle(uint8_t phase) {
    return phase < 64u ? (uint8_t)((63u - phase) * 2u) :
                         (uint8_t)((phase - 64u) * 2u);
}

static uint16_t operator_amplitude_modulation(const struct ym_operator *op,
                                              const struct ym_channel *channel,
                                              uint8_t lfo_phase) {
    static const uint8_t ams_shift[4] = {7, 3, 1, 0};
    if (op->amplitude_modulation == 0u) {
        return 0u;
    }
    return (uint16_t)(lfo_amplitude_triangle(lfo_phase) >>
                      ams_shift[channel->ams]);
}

static int32_t run_channel(gmdj_ym2612 *ym, size_t channel_index,
                           uint8_t lfo_phase, uint8_t lfo_enabled) {
    struct ym_channel *channel = &ym->channels[channel_index];
    struct ym_operator *op = channel->operators;
    int32_t output[4] = {0, 0, 0, 0};
    int32_t feedback = 0;
    int32_t m2 = 0;
    int32_t c1 = 0;
    int32_t c2 = 0;
    int32_t memory = 0;
    int32_t result = 0;
    uint8_t carriers = logical_carrier_mask[channel->algorithm];
    uint32_t phase_increment[4];
    uint16_t amplitude_modulation[4] = {0, 0, 0, 0};
    size_t index;
    for (index = 0; index < 4u; ++index) {
        uint16_t frequency_number;
        uint8_t block;
        operator_frequency(ym, channel_index, index, &frequency_number, &block);
        phase_increment[index] = phase_increment_for(
            &op[index], frequency_number, block, channel->fms, lfo_phase,
            lfo_enabled);
        if (lfo_enabled != 0u) {
            amplitude_modulation[index] = operator_amplitude_modulation(
                &op[index], channel, lfo_phase);
        }
    }
    if (channel->feedback != 0u) {
        int64_t feedback_sum = (int64_t)op[0].previous_output[0] +
                               op[0].previous_output[1];
        feedback = signed_floor_shift(feedback_sum,
                                      9u - channel->feedback);
    }

    output[0] = run_operator(&op[0], feedback, phase_increment[0],
                             amplitude_modulation[0],
                             (uint8_t)(carriers & 1u));

    /* Operators are evaluated as M1, M2, C1, C2. Algorithms 0-3 and 5
     * route one value through the chip's one-sample MEM delay. */
    switch (channel->algorithm) {
    case 0:
        m2 = channel->memory;
        c1 = output[0];
        break;
    case 1:
        m2 = channel->memory;
        memory = output[0];
        break;
    case 2:
        m2 = channel->memory;
        c2 = output[0];
        break;
    case 3:
        c2 = channel->memory;
        c1 = output[0];
        break;
    case 4:
        memory = channel->memory;
        c1 = output[0];
        break;
    case 5:
        m2 = channel->memory;
        memory = c1 = c2 = output[0];
        break;
    case 6:
        memory = channel->memory;
        c1 = output[0];
        break;
    default:
        memory = channel->memory;
        result = output[0];
        break;
    }

    output[2] = run_operator(&op[2], m2, phase_increment[2],
                             amplitude_modulation[2],
                             (uint8_t)(carriers & 4u));
    if (channel->algorithm <= 4u) {
        c2 += output[2];
    } else {
        result += output[2];
    }

    output[1] = run_operator(&op[1], c1, phase_increment[1],
                             amplitude_modulation[1],
                             (uint8_t)(carriers & 2u));
    if (channel->algorithm <= 3u) {
        memory += output[1];
    } else {
        result += output[1];
    }

    output[3] = run_operator(&op[3], c2, phase_increment[3],
                             amplitude_modulation[3],
                             (uint8_t)(carriers & 8u));
    result += output[3];
    channel->memory = memory;
    return result;
}

static struct ym_operator *operator_for_register(gmdj_ym2612 *ym,
                                                  uint8_t port,
                                                  uint8_t address,
                                                  struct ym_channel **channel_out) {
    uint8_t local_channel = (uint8_t)(address & 3u);
    uint8_t register_slot;
    uint8_t logical_slot;
    uint8_t channel_index;
    if (local_channel == 3u) {
        return NULL;
    }
    channel_index = (uint8_t)(local_channel + (port != 0u ? 3u : 0u));
    register_slot = (uint8_t)((address >> 2) & 3u);
    logical_slot = register_slot_to_logical[register_slot];
    *channel_out = &ym->channels[channel_index];
    return &ym->channels[channel_index].operators[logical_slot];
}

static void write_operator_register(gmdj_ym2612 *ym, uint8_t port,
                                    uint8_t address, uint8_t value) {
    struct ym_channel *channel = NULL;
    struct ym_operator *op = operator_for_register(ym, port, address, &channel);
    uint8_t group = (uint8_t)(address & 0xf0u);
    if (op == NULL || channel == NULL) {
        return;
    }
    switch (group) {
    case 0x30:
        op->detune = (uint8_t)((value >> 4) & 7u);
        op->multiplier = (uint8_t)(value & 15u);
        refresh_channel(ym, (size_t)(channel - ym->channels));
        break;
    case 0x40:
        op->total_level = (uint8_t)(value & 0x7fu);
        break;
    case 0x50:
        op->rate_scale = (uint8_t)((value >> 6) & 3u);
        op->attack_rate = (uint8_t)(value & 0x1fu);
        set_envelope_state(op, op->envelope_state,
                           current_operator_key_code(ym, channel, op));
        break;
    case 0x60:
        op->amplitude_modulation = (uint8_t)((value >> 7) & 1u);
        op->first_decay_rate = (uint8_t)(value & 0x1fu);
        set_envelope_state(op, op->envelope_state,
                           current_operator_key_code(ym, channel, op));
        break;
    case 0x70:
        op->second_decay_rate = (uint8_t)(value & 0x1fu);
        set_envelope_state(op, op->envelope_state,
                           current_operator_key_code(ym, channel, op));
        break;
    case 0x80:
    {
        uint8_t key_code = current_operator_key_code(ym, channel, op);
        op->sustain_level = (uint8_t)((value >> 4) & 15u);
        op->release_rate = (uint8_t)(value & 15u);
        op->sustain_threshold = (uint16_t)((op->sustain_level == 15u ? 31u :
                                            op->sustain_level) * 32u);
        if (op->envelope_state == GMDJ_YM2612_DECAY &&
            op->envelope >= op->sustain_threshold) {
            set_envelope_state(op, GMDJ_YM2612_SUSTAIN, key_code);
        } else {
            set_envelope_state(op, op->envelope_state, key_code);
        }
        break;
    }
    case 0x90:
    {
        uint8_t old_attack = (uint8_t)((op->ssg_eg >> 2) & 1u);
        uint8_t new_attack = (uint8_t)((value >> 2) & 1u);
        op->ssg_inverted ^= (uint8_t)(old_attack ^ new_attack);
        op->ssg_eg = (uint8_t)(value & 15u);
        /* A live shape write preserves the SSG circuit's raw inversion latch.
         * Clear the local hold marker so the new shape can be evaluated on
         * the next native sample. */
        op->ssg_holding = 0u;
        break;
    }
    default:
        break;
    }
}

static void write_frequency(gmdj_ym2612 *ym, uint8_t port,
                            uint8_t address, uint8_t value) {
    uint8_t local_channel = (uint8_t)(address & 3u);
    uint8_t channel_index;
    struct ym_channel *channel;
    if (local_channel == 3u) {
        return;
    }
    channel_index = (uint8_t)(local_channel + (port != 0u ? 3u : 0u));
    channel = &ym->channels[channel_index];
    if ((address & 4u) != 0u) {
        ym->frequency_high[port != 0u ? 1 : 0] = (uint8_t)(value & 0x3fu);
    } else {
        uint8_t high = ym->frequency_high[port != 0u ? 1 : 0];
        channel->frequency_number = (uint16_t)(((uint16_t)(high & 7u) << 8) | value);
        channel->block = (uint8_t)((high >> 3) & 7u);
        refresh_channel(ym, channel_index);
    }
}

static void write_special_frequency(gmdj_ym2612 *ym, uint8_t address,
                                    uint8_t value) {
    uint8_t index = (uint8_t)(address & 3u);
    if (index >= 3u) {
        return;
    }
    if ((address & 4u) != 0u) {
        ym->special_frequency_high = (uint8_t)(value & 0x3fu);
    } else {
        uint8_t high = ym->special_frequency_high;
        ym->special_frequency_number[index] =
            (uint16_t)(((uint16_t)(high & 7u) << 8) | value);
        ym->special_block[index] = (uint8_t)((high >> 3) & 7u);
        refresh_channel(ym, 2u);
    }
}

static void write_channel_register(gmdj_ym2612 *ym, uint8_t port,
                                   uint8_t address, uint8_t value) {
    uint8_t local_channel = (uint8_t)(address & 3u);
    uint8_t channel_index;
    struct ym_channel *channel;
    if (local_channel == 3u) {
        return;
    }
    channel_index = (uint8_t)(local_channel + (port != 0u ? 3u : 0u));
    channel = &ym->channels[channel_index];
    if ((address & 0xfcu) == 0xb0u) {
        channel->algorithm = (uint8_t)(value & 7u);
        channel->feedback = (uint8_t)((value >> 3) & 7u);
    } else if ((address & 0xfcu) == 0xb4u) {
        channel->pan_left = (uint8_t)((value >> 7) & 1u);
        channel->pan_right = (uint8_t)((value >> 6) & 1u);
        channel->ams = (uint8_t)((value >> 4) & 3u);
        channel->fms = (uint8_t)(value & 7u);
    }
}

static void begin_key_on(struct ym_operator *op, uint8_t key_code) {
    op->phase = 0u;
    op->ssg_inverted = (uint8_t)((op->ssg_eg >> 2) & 1u);
    op->ssg_holding = 0u;
    restart_envelope(op, key_code);
}

static void write_key(gmdj_ym2612 *ym, uint8_t value) {
    uint8_t code = (uint8_t)(value & 7u);
    uint8_t channel_index;
    uint8_t key_code;
    size_t index;
    struct ym_channel *channel;
    if (code == 3u || code == 7u) {
        return;
    }
    channel_index = code >= 4u ? (uint8_t)(code - 1u) : code;
    channel = &ym->channels[channel_index];
    for (index = 0; index < YM_OPERATORS; ++index) {
        struct ym_operator *op = &channel->operators[index];
        uint8_t on = (uint8_t)((value >> (4u + index)) & 1u);
        uint16_t frequency_number;
        uint8_t block;
        operator_frequency(ym, channel_index, index, &frequency_number, &block);
        key_code = frequency_key_code(frequency_number, block);
        if (on != 0u && op->key_on == 0u) {
            op->key_on = 1u;
            begin_key_on(op, key_code);
        } else if (on == 0u && op->key_on != 0u) {
            op->key_on = 0u;
            op->envelope = effective_envelope(op);
            op->ssg_inverted = 0u;
            op->ssg_holding = 0u;
            if ((op->ssg_eg & 8u) != 0u && op->envelope >= 512u) {
                op->envelope = YM_ENV_MAX;
                set_envelope_state(op, GMDJ_YM2612_OFF, key_code);
            } else {
                set_envelope_state(op, GMDJ_YM2612_RELEASE, key_code);
            }
        }
    }
}

static void csm_key_on(gmdj_ym2612 *ym) {
    size_t index;
    struct ym_channel *channel = &ym->channels[2];
    for (index = 0; index < YM_OPERATORS; ++index) {
        struct ym_operator *op = &channel->operators[index];
        uint16_t frequency_number;
        uint8_t block;
        operator_frequency(ym, 2u, index, &frequency_number, &block);
        if (op->key_on == 0u) {
            begin_key_on(op, frequency_key_code(frequency_number, block));
        }
    }
}

static void csm_key_off(gmdj_ym2612 *ym) {
    size_t index;
    struct ym_channel *channel = &ym->channels[2];
    for (index = 0; index < YM_OPERATORS; ++index) {
        struct ym_operator *op = &channel->operators[index];
        uint16_t frequency_number;
        uint8_t block;
        operator_frequency(ym, 2u, index, &frequency_number, &block);
        if (op->key_on == 0u) {
            set_envelope_state(op, GMDJ_YM2612_RELEASE,
                               frequency_key_code(frequency_number, block));
        }
    }
}

static void write_mode(gmdj_ym2612 *ym, uint8_t value) {
    uint8_t previous = ym->mode;
    if ((value & 0x10u) != 0u) {
        ym->status &= (uint8_t)~1u;
    }
    if ((value & 0x20u) != 0u) {
        ym->status &= (uint8_t)~2u;
    }
    if ((value & 0xc0u) != 0x80u && ym->csm_key_off_pending != 0u) {
        csm_key_off(ym);
        ym->csm_key_off_pending = 0u;
    }
    ym->mode = value;
    if ((value & 1u) != 0u && (previous & 1u) == 0u) {
        ym->timer_a_counter = ym->timer_a_value;
    }
    if ((value & 2u) != 0u && (previous & 2u) == 0u) {
        ym->timer_b_counter = ym->timer_b_value;
        ym->timer_b_prescaler = 0u;
    }
    if (((value ^ previous) & 0xc0u) != 0u) {
        refresh_channel(ym, 2u);
    }
}

static void timer_step(gmdj_ym2612 *ym) {
    uint8_t csm_was_pending = ym->csm_key_off_pending;
    uint8_t csm_overflow = 0u;
    if ((ym->mode & 1u) != 0u) {
        if (++ym->timer_a_counter >= 1024u) {
            ym->timer_a_counter = ym->timer_a_value;
            if ((ym->mode & 4u) != 0u) {
                ym->status |= 1u;
            }
            if ((ym->mode & 0xc0u) == 0x80u) {
                if (csm_was_pending == 0u) {
                    csm_key_on(ym);
                }
                csm_overflow = 1u;
            }
        }
    }
    if ((ym->mode & 2u) != 0u && ++ym->timer_b_prescaler >= 16u) {
        ym->timer_b_prescaler = 0u;
        if (++ym->timer_b_counter >= 256u) {
            ym->timer_b_counter = ym->timer_b_value;
            if ((ym->mode & 8u) != 0u) {
                ym->status |= 2u;
            }
        }
    }
    if (csm_was_pending != 0u && csm_overflow == 0u) {
        csm_key_off(ym);
    }
    ym->csm_key_off_pending = csm_overflow;
}

size_t gmdj_ym2612_size(void) {
    return sizeof(gmdj_ym2612);
}

gmdj_ym2612 *gmdj_ym2612_init(void *memory, size_t size) {
    gmdj_ym2612 *ym;
    if (memory == NULL || size < sizeof(gmdj_ym2612)) {
        return NULL;
    }
    ym = (gmdj_ym2612 *)memory;
    gmdj_ym2612_reset(ym);
    return ym;
}

void gmdj_ym2612_reset(gmdj_ym2612 *ym) {
    size_t channel_index;
    size_t operator_index;
    if (ym == NULL) {
        return;
    }
    memset(ym, 0, sizeof(*ym));
    ym->dac_data = 0x80u;
    for (channel_index = 0; channel_index < YM_CHANNELS; ++channel_index) {
        struct ym_channel *channel = &ym->channels[channel_index];
        for (operator_index = 0; operator_index < YM_OPERATORS; ++operator_index) {
            struct ym_operator *op = &channel->operators[operator_index];
            op->envelope = YM_ENV_MAX;
            op->sustain_threshold = YM_ENV_MAX;
            op->envelope_state = GMDJ_YM2612_OFF;
            op->rate_row = 18u;
        }
    }
}

void gmdj_ym2612_write(gmdj_ym2612 *ym, uint8_t port,
                       uint8_t address, uint8_t value) {
    uint8_t part;
    if (ym == NULL) {
        return;
    }
    part = port != 0u ? 1u : 0u;
    ym->registers[part][address] = value;
    if (part == 0u) {
        switch (address) {
        case 0x22:
        {
            uint8_t previous_lfo = ym->lfo;
            if ((value & 8u) != 0u && (previous_lfo & 8u) != 0u) {
                uint8_t old_period = lfo_period[previous_lfo & 7u];
                uint8_t new_period = lfo_period[value & 7u];
                uint8_t elapsed = ym->lfo_countdown == 0u ? 0u :
                    (uint8_t)(old_period - ym->lfo_countdown);
                ym->lfo_countdown = elapsed >= new_period ? 1u :
                    (uint8_t)(new_period - elapsed);
            }
            ym->lfo = value;
            if ((value & 8u) == 0u) {
                ym->lfo_phase = 0u;
                ym->lfo_countdown = 0u;
            }
            return;
        }
        case 0x24:
            ym->timer_a_value = (uint16_t)(((uint16_t)value << 2) |
                                            ym->timer_a_low);
            return;
        case 0x25:
            ym->timer_a_low = (uint8_t)(value & 3u);
            ym->timer_a_value = (uint16_t)(((uint16_t)ym->registers[0][0x24] << 2) |
                                            ym->timer_a_low);
            return;
        case 0x26:
            ym->timer_b_value = value;
            return;
        case 0x27:
            write_mode(ym, value);
            return;
        case 0x28:
            write_key(ym, value);
            return;
        case 0x2a:
            ym->dac_data = value;
            return;
        case 0x2b:
            ym->dac_enabled = (uint8_t)((value >> 7) & 1u);
            return;
        default:
            break;
        }
    }
    if (part == 0u && address >= 0xa8u && address <= 0xaeu) {
        write_special_frequency(ym, address, value);
    } else if (address >= 0x30u && address <= 0x9fu) {
        write_operator_register(ym, part, address, value);
    } else if (address >= 0xa0u && address <= 0xa6u) {
        write_frequency(ym, part, address, value);
    } else if (address >= 0xb0u && address <= 0xb6u) {
        write_channel_register(ym, part, address, value);
    }
}

uint8_t gmdj_ym2612_status(const gmdj_ym2612 *ym) {
    return ym != NULL ? ym->status : 0u;
}

void gmdj_ym2612_step(gmdj_ym2612 *ym, int32_t channels[6],
                      int32_t *left, int32_t *right) {
    int32_t left_sum = 0;
    int32_t right_sum = 0;
    size_t channel_index;
    if (ym == NULL || channels == NULL || left == NULL || right == NULL) {
        return;
    }

    for (channel_index = 0; channel_index < YM_CHANNELS; ++channel_index) {
        size_t operator_index;
        for (operator_index = 0u; operator_index < YM_OPERATORS;
             ++operator_index) {
            uint16_t frequency_number;
            uint8_t block;
            operator_frequency(ym, channel_index, operator_index,
                               &frequency_number, &block);
            update_ssg_envelope(
                &ym->channels[channel_index].operators[operator_index],
                frequency_key_code(frequency_number, block));
        }
    }

    for (channel_index = 0; channel_index < YM_CHANNELS; ++channel_index) {
        struct ym_channel *channel = &ym->channels[channel_index];
        int32_t sample;
        if (channel_index == 5u && ym->dac_enabled != 0u) {
            sample = ((int32_t)ym->dac_data - 128) * 64;
        } else {
            sample = run_channel(ym, channel_index, ym->lfo_phase,
                                 (uint8_t)((ym->lfo & 8u) != 0u));
        }
        sample = clamp_channel_output(sample);
        channels[channel_index] = sample;
        if (channel->pan_left != 0u) {
            left_sum += sample;
        }
        if (channel->pan_right != 0u) {
            right_sum += sample;
        }
        if (sample < 0) {
            left_sum -= (4 - channel->pan_left) * 32;
            right_sum -= (4 - channel->pan_right) * 32;
        } else {
            left_sum += 4 * 32;
            right_sum += 4 * 32;
        }
    }
    *left = left_sum;
    *right = right_sum;

    /* OPN2 latches the current phase/envelope state for this sample and then
     * advances the global LFO and envelope generator for the next one. */
    if ((ym->lfo & 8u) != 0u) {
        if (ym->lfo_countdown == 0u) {
            ym->lfo_countdown = lfo_period[ym->lfo & 7u];
        }
        if (--ym->lfo_countdown == 0u) {
            ym->lfo_phase = (uint8_t)((ym->lfo_phase + 1u) & 127u);
        }
    }

    if (++ym->envelope_subcycle >= 3u) {
        ym->envelope_subcycle = 0u;
        ++ym->envelope_counter;
        /* The hardware EG counter is 12-bit and skips zero on wrap. Slow
         * rates observe this boundary directly. */
        if (ym->envelope_counter == 4096u) {
            ym->envelope_counter = 1u;
        }
        for (channel_index = 0; channel_index < YM_CHANNELS; ++channel_index) {
            struct ym_channel *channel = &ym->channels[channel_index];
            size_t operator_index;
            for (operator_index = 0; operator_index < YM_OPERATORS; ++operator_index) {
                uint16_t frequency_number;
                uint8_t block;
                operator_frequency(ym, channel_index, operator_index,
                                   &frequency_number, &block);
                envelope_step(&channel->operators[operator_index],
                              ym->envelope_counter,
                              frequency_key_code(frequency_number, block));
            }
        }
    }
    timer_step(ym);
}

void gmdj_ym2612_get_state(const gmdj_ym2612 *ym,
                           gmdj_ym2612_state *state) {
    size_t channel_index;
    if (ym == NULL || state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    for (channel_index = 0; channel_index < YM_CHANNELS; ++channel_index) {
        const struct ym_channel *source_channel = &ym->channels[channel_index];
        gmdj_ym2612_channel_state *target_channel = &state->channels[channel_index];
        size_t operator_index;
        target_channel->frequency_number = source_channel->frequency_number;
        target_channel->block = source_channel->block;
        target_channel->algorithm = source_channel->algorithm;
        target_channel->feedback = source_channel->feedback;
        target_channel->pan_left = source_channel->pan_left;
        target_channel->pan_right = source_channel->pan_right;
        target_channel->ams = source_channel->ams;
        target_channel->fms = source_channel->fms;
        for (operator_index = 0; operator_index < YM_OPERATORS; ++operator_index) {
            const struct ym_operator *source = &source_channel->operators[operator_index];
            gmdj_ym2612_operator_state *target = &target_channel->operators[operator_index];
            target->phase = source->phase;
            target->phase_increment = source->phase_increment;
            target->envelope = source->envelope;
            target->effective_envelope = effective_envelope(source);
            target->multiplier = source->multiplier;
            target->detune = source->detune;
            target->total_level = source->total_level;
            target->rate_scale = source->rate_scale;
            target->attack_rate = source->attack_rate;
            target->first_decay_rate = source->first_decay_rate;
            target->second_decay_rate = source->second_decay_rate;
            target->release_rate = source->release_rate;
            target->sustain_level = source->sustain_level;
            target->amplitude_modulation = source->amplitude_modulation;
            target->ssg_eg = source->ssg_eg;
            target->ssg_inverted = source->ssg_inverted;
            target->ssg_holding = source->ssg_holding;
            target->key_on = source->key_on;
            target->envelope_state = source->envelope_state;
            target->effective_rate = source->effective_rate;
        }
    }
    state->lfo = ym->lfo;
    state->mode = ym->mode;
    state->dac_enabled = ym->dac_enabled;
    state->dac_data = ym->dac_data;
    state->status = ym->status;
    state->lfo_phase = ym->lfo_phase;
    state->timer_a_value = ym->timer_a_value;
    state->timer_b_value = ym->timer_b_value;
    state->envelope_counter = ym->envelope_counter;
}

/*
 * Controlled native-rate YM2612 trace generator.
 *
 * Build this file with either GMDJ_TRACE_PORTABLE and src/ym2612.c, or with
 * GMDJ_TRACE_GPGX and the separately obtained Genesis Plus GX MAME YM2612
 * source. The external oracle source is deliberately not vendored here.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(GMDJ_TRACE_PORTABLE)
#include "gmdj/ym2612.h"
#elif defined(GMDJ_TRACE_GPGX)
void YM2612Init(void);
void YM2612ResetChip(void);
void YM2612Write(unsigned int port, unsigned int value);
void YM2612Update(int *buffer, int length);
void YM2612Config(int type);
unsigned int YM2612Read(void);
#else
#error "select GMDJ_TRACE_PORTABLE or GMDJ_TRACE_GPGX"
#endif

static void write_register(
#if defined(GMDJ_TRACE_PORTABLE)
    gmdj_ym2612 *ym,
#endif
    uint8_t part, uint8_t address, uint8_t value) {
#if defined(GMDJ_TRACE_PORTABLE)
    gmdj_ym2612_write(ym, part, address, value);
#else
    YM2612Write((unsigned int)part * 2u, address);
    YM2612Write((unsigned int)part * 2u + 1u, value);
#endif
}

static void frequency_for_key_code(unsigned key_code,
                                   uint8_t *frequency_high,
                                   uint8_t *frequency_low) {
    static const uint16_t representative_fnum[4] = {
        6u << 7, 7u << 7, 8u << 7, 9u << 7
    };
    uint16_t fnum = representative_fnum[key_code & 3u];
    *frequency_high = (uint8_t)(((key_code >> 2) << 3) |
                                ((fnum >> 8) & 7u));
    *frequency_low = (uint8_t)fnum;
}

int main(int argc, char **argv) {
    static const uint8_t logical_register_offset[4] = {0u, 8u, 4u, 12u};
    const char *profile;
    unsigned value;
    unsigned sample_count;
    unsigned index;
    uint8_t multiplier[4] = {1u, 1u, 1u, 1u};
    uint8_t detune[4] = {0u, 0u, 0u, 0u};
    uint8_t total_level[4] = {127u, 127u, 127u, 127u};
    uint8_t attack[4] = {31u, 31u, 31u, 31u};
    uint8_t first_decay[4] = {0u, 0u, 0u, 0u};
    uint8_t second_decay[4] = {0u, 0u, 0u, 0u};
    uint8_t sustain_level[4] = {15u, 15u, 15u, 15u};
    uint8_t release[4] = {15u, 15u, 15u, 15u};
    uint8_t rate_scale[4] = {0u, 0u, 0u, 0u};
    uint8_t amplitude_modulation[4] = {0u, 0u, 0u, 0u};
    uint8_t ssg_eg[4] = {0u, 0u, 0u, 0u};
    uint8_t algorithm = 7u;
    uint8_t feedback = 0u;
    uint8_t ams = 0u;
    uint8_t fms = 0u;
    uint8_t pan = 3u;
    uint8_t key_mask = 0xf0u;
    uint8_t frequency_high = 0x1bu;
    uint8_t frequency_low = 0x8eu;
    uint8_t lfo_enabled = 0u;
    uint8_t lfo_rate = 0u;
    uint8_t channel = 0u;
    uint8_t special_mode = 0u;
    uint8_t dac_stream = 0u;
    uint8_t timer_status = 0u;
    uint8_t dynamic_profile = 0u;
    uint32_t stress_state = 0u;
    uint16_t csm_period = 0u;
#if defined(GMDJ_TRACE_PORTABLE)
    void *memory;
    gmdj_ym2612 *ym;
#endif
    if (argc != 4) {
        fprintf(stderr, "usage: %s PROFILE VALUE SAMPLE_COUNT\n", argv[0]);
        return 2;
    }
    profile = argv[1];
    value = (unsigned)strtoul(argv[2], NULL, 10);
    sample_count = (unsigned)strtoul(argv[3], NULL, 10);
    if (sample_count == 0u || sample_count > 10000000u) {
        fprintf(stderr, "invalid trace arguments\n");
        return 2;
    }

    if (strcmp(profile, "sine") == 0) {
        if (value != 0u) return 2;
        total_level[3] = 0u;
    } else if (strcmp(profile, "feedback") == 0 && value <= 7u) {
        feedback = (uint8_t)value;
        total_level[0] = 20u;
    } else if (strcmp(profile, "algorithm") == 0 && value <= 7u) {
        algorithm = (uint8_t)value;
        for (index = 0u; index < 4u; ++index) {
            multiplier[index] = (uint8_t)(index + 1u);
            total_level[index] = 32u;
        }
    } else if (strcmp(profile, "detune") == 0 && value <= 7u) {
        detune[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "detune-keycode") == 0 && value <= 255u) {
        unsigned key_code = value & 31u;
        detune[3] = (uint8_t)(value >> 5);
        frequency_for_key_code(key_code, &frequency_high, &frequency_low);
        total_level[3] = 0u;
    } else if (strcmp(profile, "multiplier") == 0 && value <= 15u) {
        multiplier[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "total-level") == 0 && value <= 127u) {
        total_level[3] = (uint8_t)value;
    } else if (strcmp(profile, "block") == 0 && value <= 7u) {
        frequency_high = (uint8_t)((value << 3) | 3u);
        total_level[3] = 0u;
    } else if (strcmp(profile, "fnum") == 0 && value <= 2047u) {
        frequency_high = (uint8_t)(0x18u | ((value >> 8) & 7u));
        frequency_low = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "pan") == 0 && value <= 3u) {
        pan = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "key-mask") == 0 && value <= 15u) {
        key_mask = (uint8_t)(value << 4);
        for (index = 0u; index < 4u; ++index) {
            total_level[index] = 32u;
        }
    } else if (strcmp(profile, "attack") == 0 && value <= 31u) {
        attack[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "decay") == 0 && value <= 31u) {
        first_decay[3] = (uint8_t)value;
        sustain_level[3] = 8u;
        total_level[3] = 0u;
    } else if (strcmp(profile, "second-decay") == 0 && value <= 31u) {
        first_decay[3] = 31u;
        second_decay[3] = (uint8_t)value;
        sustain_level[3] = 1u;
        total_level[3] = 0u;
    } else if (strcmp(profile, "sustain-level") == 0 && value <= 15u) {
        first_decay[3] = 31u;
        second_decay[3] = 4u;
        sustain_level[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "release") == 0 && value <= 15u) {
        release[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "rate-scale-keycode") == 0 && value <= 127u) {
        unsigned key_code = value & 31u;
        rate_scale[3] = (uint8_t)(value >> 5);
        frequency_for_key_code(key_code, &frequency_high, &frequency_low);
        attack[3] = 8u;
        first_decay[3] = 6u;
        second_decay[3] = 4u;
        sustain_level[3] = 8u;
        release[3] = 5u;
        total_level[3] = 0u;
    } else if (strcmp(profile, "fms") == 0 && value <= 7u) {
        fms = (uint8_t)value;
        lfo_enabled = 1u;
        lfo_rate = 6u;
        total_level[3] = 0u;
    } else if (strcmp(profile, "ams") == 0 && value <= 3u) {
        ams = (uint8_t)value;
        lfo_enabled = 1u;
        lfo_rate = 6u;
        amplitude_modulation[3] = 1u;
        total_level[3] = 0u;
    } else if (strcmp(profile, "lfo-rate") == 0 && value <= 7u) {
        lfo_enabled = 1u;
        lfo_rate = (uint8_t)value;
        ams = 3u;
        fms = 7u;
        amplitude_modulation[3] = 1u;
        total_level[3] = 0u;
    } else if (strcmp(profile, "ssg") == 0 &&
               value >= 8u && value <= 15u) {
        first_decay[3] = 31u;
        second_decay[3] = 31u;
        sustain_level[3] = 15u;
        ssg_eg[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "ssg-slow") == 0 &&
               value >= 8u && value <= 15u) {
        attack[3] = 6u;
        first_decay[3] = 7u;
        second_decay[3] = 5u;
        sustain_level[3] = 15u;
        ssg_eg[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "ssg-release") == 0 &&
               value >= 8u && value <= 15u) {
        first_decay[3] = 8u;
        second_decay[3] = 3u;
        sustain_level[3] = 15u;
        release[3] = 5u;
        ssg_eg[3] = (uint8_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "special") == 0 && value <= 3u) {
        channel = 2u;
        special_mode = (uint8_t)value;
        for (index = 0u; index < 4u; ++index) {
            multiplier[index] = (uint8_t)(index + 1u);
            total_level[index] = 32u;
        }
    } else if (strcmp(profile, "special-lfo") == 0 && value <= 7u) {
        channel = 2u;
        special_mode = 2u;
        lfo_enabled = 1u;
        lfo_rate = 6u;
        fms = (uint8_t)value;
        for (index = 0u; index < 4u; ++index) {
            multiplier[index] = (uint8_t)(index + 1u);
            total_level[index] = 32u;
        }
    } else if (strcmp(profile, "dynamic-operator") == 0 && value == 0u) {
        algorithm = 0u;
        feedback = 3u;
        lfo_enabled = 1u;
        lfo_rate = 2u;
        ams = 1u;
        fms = 2u;
        for (index = 0u; index < 4u; ++index) {
            multiplier[index] = (uint8_t)(index + 1u);
            total_level[index] = 28u;
            first_decay[index] = 8u;
            second_decay[index] = 4u;
            sustain_level[index] = 8u;
            release[index] = 6u;
            amplitude_modulation[index] = (uint8_t)(index & 1u);
        }
        dynamic_profile = 3u;
    } else if (strcmp(profile, "dynamic-ssg") == 0 && value == 0u) {
        attack[3] = 6u;
        first_decay[3] = 7u;
        second_decay[3] = 5u;
        sustain_level[3] = 15u;
        release[3] = 5u;
        ssg_eg[3] = 8u;
        total_level[3] = 0u;
        dynamic_profile = 1u;
    } else if (strcmp(profile, "dynamic-special") == 0 && value == 0u) {
        channel = 2u;
        special_mode = 2u;
        lfo_enabled = 1u;
        lfo_rate = 6u;
        fms = 5u;
        for (index = 0u; index < 4u; ++index) {
            multiplier[index] = (uint8_t)(index + 1u);
            total_level[index] = 32u;
        }
        dynamic_profile = 2u;
    } else if (strcmp(profile, "dynamic-dac") == 0 && value == 0u) {
        total_level[3] = 0u;
        dynamic_profile = 4u;
    } else if (strcmp(profile, "stress") == 0 && value <= 7u) {
        lfo_enabled = 1u;
        lfo_rate = 3u;
        total_level[3] = 0u;
        dynamic_profile = 5u;
        stress_state = 0x6d2b79f5u ^ ((uint32_t)value * 0x9e3779b9u);
    } else if (strcmp(profile, "dac") == 0 && value <= 2u) {
        dac_stream = (uint8_t)(value + 1u);
    } else if (strcmp(profile, "csm") == 0 &&
               value >= 1u && value <= 1024u) {
        channel = 2u;
        csm_period = (uint16_t)value;
        total_level[3] = 0u;
    } else if (strcmp(profile, "timer-status") == 0 && value == 0u) {
        timer_status = 1u;
        total_level[3] = 0u;
    } else {
        fprintf(stderr, "invalid trace profile or value\n");
        return 2;
    }

#if defined(GMDJ_TRACE_PORTABLE)
    memory = calloc(1u, gmdj_ym2612_size());
    ym = gmdj_ym2612_init(memory, gmdj_ym2612_size());
    if (ym == NULL) {
        free(memory);
        return 3;
    }
    gmdj_ym2612_reset(ym);
#else
    YM2612Init();
    YM2612Config(0); /* YM2612_DISCRETE in the reference core. */
    YM2612ResetChip();
#endif

    if (lfo_enabled != 0u) {
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x22u, (uint8_t)(8u | lfo_rate));
    }

    for (index = 0u; index < 4u && dac_stream == 0u; ++index) {
        uint8_t offset = logical_register_offset[index];
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x30u + offset + channel),
            (uint8_t)((detune[index] << 4) | multiplier[index]));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x40u + offset + channel), total_level[index]);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x50u + offset + channel),
            (uint8_t)((rate_scale[index] << 6) | attack[index]));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x60u + offset + channel),
            (uint8_t)((amplitude_modulation[index] << 7) |
                      first_decay[index]));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x70u + offset + channel), second_decay[index]);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x80u + offset + channel),
            (uint8_t)((sustain_level[index] << 4) | release[index]));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0x90u + offset + channel), ssg_eg[index]);
    }
    if (dac_stream == 0u) {
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0xb0u + channel),
            (uint8_t)((feedback << 3) | algorithm));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0xb4u + channel),
            (uint8_t)((pan << 6) | (ams << 4) | fms));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x28u, channel);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0xa4u + channel), frequency_high);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, (uint8_t)(0xa0u + channel), frequency_low);
    }

    if (special_mode != 0u) {
        static const uint8_t special_high[3][3] = {
            {0x1bu, 0x1bu, 0x1bu},
            {0x13u, 0x1bu, 0x23u},
            {0x0au, 0x12u, 0x1au}
        };
        static const uint8_t special_low[3][3] = {
            {0x8eu, 0x8eu, 0x8eu},
            {0x40u, 0xa0u, 0xf0u},
            {0x22u, 0x66u, 0xaau}
        };
        uint8_t pattern = (uint8_t)(special_mode - 1u);
        for (index = 0u; index < 3u; ++index) {
            write_register(
#if defined(GMDJ_TRACE_PORTABLE)
                ym,
#endif
                0u, (uint8_t)(0xacu + index), special_high[pattern][index]);
            write_register(
#if defined(GMDJ_TRACE_PORTABLE)
                ym,
#endif
                0u, (uint8_t)(0xa8u + index), special_low[pattern][index]);
        }
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x27u, 0x40u);
    }

    if (csm_period != 0u) {
        uint16_t timer_value = (uint16_t)(1024u - csm_period);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x24u, (uint8_t)(timer_value >> 2));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x25u, (uint8_t)(timer_value & 3u));
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x27u, 0x85u);
    } else if (dac_stream == 0u) {
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x28u, (uint8_t)(key_mask | channel));
    } else {
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            1u, 0xb6u, 0xc0u);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x2bu, 0x80u);
    }

    if (timer_status != 0u) {
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x24u, 0xffu);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x25u, 0x00u);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x26u, 0xfeu);
        write_register(
#if defined(GMDJ_TRACE_PORTABLE)
            ym,
#endif
            0u, 0x27u, 0x0fu);
    }

    for (index = 0u; index < sample_count; ++index) {
#if defined(GMDJ_TRACE_PORTABLE)
#define DYNAMIC_WRITE(part, address, data) \
        write_register(ym, (part), (address), (data))
#else
#define DYNAMIC_WRITE(part, address, data) \
        write_register((part), (address), (data))
#endif
        if (dynamic_profile == 1u) {
            if (index == 512u) DYNAMIC_WRITE(0u, 0x9cu, 0x0cu);
            else if (index == 1024u) DYNAMIC_WRITE(0u, 0x9cu, 0x0au);
            else if (index == 1536u) DYNAMIC_WRITE(0u, 0x5cu, 0x4au);
            else if (index == 2048u) DYNAMIC_WRITE(0u, 0x7cu, 0x0cu);
            else if (index == 4096u) DYNAMIC_WRITE(0u, 0x28u, 0x00u);
            else if (index == 6144u) DYNAMIC_WRITE(0u, 0x9cu, 0x0fu);
            else if (index == 8192u) DYNAMIC_WRITE(0u, 0x28u, 0xf0u);
        } else if (dynamic_profile == 2u) {
            if (index == 512u) DYNAMIC_WRITE(0u, 0x52u, 0xc8u);
            else if (index == 1024u) {
                DYNAMIC_WRITE(0u, 0xacu, 0x22u);
                DYNAMIC_WRITE(0u, 0xa8u, 0x55u);
            } else if (index == 2048u) DYNAMIC_WRITE(0u, 0x27u, 0x00u);
            else if (index == 2560u) DYNAMIC_WRITE(0u, 0x27u, 0x40u);
            else if (index == 3072u) DYNAMIC_WRITE(0u, 0xb2u, 0x2bu);
            else if (index == 4096u) {
                DYNAMIC_WRITE(0u, 0xa6u, 0x12u);
                DYNAMIC_WRITE(0u, 0xa2u, 0x66u);
            } else if (index == 6144u) DYNAMIC_WRITE(0u, 0xb6u, 0xd7u);
            else if (index == 8192u) DYNAMIC_WRITE(0u, 0x28u, 0x02u);
            else if (index == 10240u) DYNAMIC_WRITE(0u, 0x28u, 0xf2u);
        } else if (dynamic_profile == 3u) {
            if (index == 256u) DYNAMIC_WRITE(0u, 0xb0u, 0x3du);
            else if (index == 512u) DYNAMIC_WRITE(0u, 0x4cu, 0x45u);
            else if (index == 768u) DYNAMIC_WRITE(0u, 0x3cu, 0x73u);
            else if (index == 1024u) {
                DYNAMIC_WRITE(0u, 0xa4u, 0x22u);
                DYNAMIC_WRITE(0u, 0xa0u, 0x44u);
            } else if (index == 1536u) DYNAMIC_WRITE(0u, 0x5cu, 0x49u);
            else if (index == 2048u) DYNAMIC_WRITE(0u, 0x6cu, 0x9fu);
            else if (index == 2560u) DYNAMIC_WRITE(0u, 0x8cu, 0x4au);
            else if (index == 3072u) DYNAMIC_WRITE(0u, 0x28u, 0xa0u);
            else if (index == 3584u) DYNAMIC_WRITE(0u, 0x28u, 0xf0u);
            else if (index == 4096u) DYNAMIC_WRITE(0u, 0x22u, 0x0fu);
            else if (index == 4608u) DYNAMIC_WRITE(0u, 0xb4u, 0xf7u);
            else if (index == 6144u) DYNAMIC_WRITE(0u, 0xb0u, 0x3fu);
            else if (index == 8192u) DYNAMIC_WRITE(0u, 0x28u, 0x00u);
            else if (index == 10240u) DYNAMIC_WRITE(0u, 0x28u, 0xf0u);
        } else if (dynamic_profile == 4u) {
            if (index == 0u) {
                DYNAMIC_WRITE(1u, 0x3eu, 0x01u);
                DYNAMIC_WRITE(1u, 0x4eu, 0x00u);
                DYNAMIC_WRITE(1u, 0x5eu, 0x1fu);
                DYNAMIC_WRITE(1u, 0x8eu, 0xffu);
                DYNAMIC_WRITE(1u, 0xb2u, 0x07u);
                DYNAMIC_WRITE(1u, 0xb6u, 0xc0u);
                DYNAMIC_WRITE(1u, 0xa6u, 0x1bu);
                DYNAMIC_WRITE(1u, 0xa2u, 0x8eu);
                DYNAMIC_WRITE(0u, 0x28u, 0xf6u);
            } else if (index == 512u) DYNAMIC_WRITE(0u, 0x2bu, 0x80u);
            else if (index == 1536u) DYNAMIC_WRITE(0u, 0x2bu, 0x00u);
            else if (index == 2048u) DYNAMIC_WRITE(0u, 0x2bu, 0x80u);
            else if (index == 3072u) DYNAMIC_WRITE(0u, 0x2bu, 0x00u);
            if ((index >= 512u && index < 1536u) ||
                (index >= 2048u && index < 3072u)) {
                DYNAMIC_WRITE(0u, 0x2au, (uint8_t)(index * 29u));
            }
        } else if (dynamic_profile == 5u) {
            if (index == 0u) {
                uint8_t stress_channel;
                for (stress_channel = 0u; stress_channel < 6u;
                     ++stress_channel) {
                    uint8_t part = (uint8_t)(stress_channel >= 3u);
                    uint8_t local = (uint8_t)(stress_channel % 3u);
                    uint8_t slot;
                    for (slot = 0u; slot < 4u; ++slot) {
                        uint8_t offset = (uint8_t)(slot * 4u);
                        DYNAMIC_WRITE(part, (uint8_t)(0x30u + offset + local),
                                      (uint8_t)(slot + 1u));
                        DYNAMIC_WRITE(part, (uint8_t)(0x40u + offset + local),
                                      (uint8_t)(20u + slot * 7u));
                        DYNAMIC_WRITE(part, (uint8_t)(0x50u + offset + local),
                                      (uint8_t)(0x1cu - slot));
                        DYNAMIC_WRITE(part, (uint8_t)(0x60u + offset + local),
                                      (uint8_t)(6u + slot));
                        DYNAMIC_WRITE(part, (uint8_t)(0x70u + offset + local),
                                      (uint8_t)(3u + slot));
                        DYNAMIC_WRITE(part, (uint8_t)(0x80u + offset + local),
                                      (uint8_t)(0x87u + slot));
                    }
                    DYNAMIC_WRITE(part, (uint8_t)(0xb0u + local),
                                  (uint8_t)(7u - (stress_channel & 3u)));
                    DYNAMIC_WRITE(part, (uint8_t)(0xb4u + local), 0xc0u);
                    DYNAMIC_WRITE(part, (uint8_t)(0xa4u + local),
                                  (uint8_t)(0x12u + stress_channel));
                    DYNAMIC_WRITE(part, (uint8_t)(0xa0u + local),
                                  (uint8_t)(0x30u + stress_channel * 19u));
                    DYNAMIC_WRITE(0u, 0x28u,
                                  (uint8_t)(0xf0u | (stress_channel >= 3u ?
                                  stress_channel + 1u : stress_channel)));
                }
            } else if ((index % 97u) == 0u) {
                uint8_t action;
                uint8_t stress_channel;
                uint8_t part;
                uint8_t local;
                uint8_t slot_offset;
                stress_state ^= stress_state << 13;
                stress_state ^= stress_state >> 17;
                stress_state ^= stress_state << 5;
                action = (uint8_t)(stress_state % 14u);
                stress_channel = (uint8_t)((stress_state >> 8) % 6u);
                part = (uint8_t)(stress_channel >= 3u);
                local = (uint8_t)(stress_channel % 3u);
                slot_offset = (uint8_t)(((stress_state >> 16) & 3u) * 4u);
                if (action <= 5u) {
                    static const uint8_t bases[6] = {
                        0x30u, 0x40u, 0x50u, 0x60u, 0x70u, 0x80u
                    };
                    DYNAMIC_WRITE(part,
                                  (uint8_t)(bases[action] + slot_offset + local),
                                  (uint8_t)(stress_state >> 24));
                } else if (action == 6u) {
                    DYNAMIC_WRITE(part,
                                  (uint8_t)(0x90u + slot_offset + local),
                                  (uint8_t)(8u | ((stress_state >> 24) & 7u)));
                } else if (action == 7u) {
                    DYNAMIC_WRITE(part, (uint8_t)(0xa4u + local),
                                  (uint8_t)(stress_state >> 24));
                    DYNAMIC_WRITE(part, (uint8_t)(0xa0u + local),
                                  (uint8_t)(stress_state >> 16));
                } else if (action == 8u) {
                    DYNAMIC_WRITE(part, (uint8_t)(0xb0u + local),
                                  (uint8_t)(stress_state >> 24));
                } else if (action == 9u) {
                    DYNAMIC_WRITE(part, (uint8_t)(0xb4u + local),
                                  (uint8_t)(0xc0u | ((stress_state >> 16) & 0x37u)));
                } else if (action == 10u) {
                    uint8_t code = stress_channel >= 3u ?
                        (uint8_t)(stress_channel + 1u) : stress_channel;
                    uint8_t key_mask = (uint8_t)((stress_state >> 20) & 0xf0u);
                    DYNAMIC_WRITE(0u, 0x28u,
                                  (uint8_t)(key_mask | code));
                } else if (action == 11u) {
                    DYNAMIC_WRITE(0u, 0x22u,
                                  (uint8_t)(8u | ((stress_state >> 24) & 7u)));
                } else if (action == 12u) {
                    uint8_t special = (uint8_t)((stress_state >> 16) % 3u);
                    DYNAMIC_WRITE(0u, (uint8_t)(0xacu + special),
                                  (uint8_t)(stress_state >> 24));
                    DYNAMIC_WRITE(0u, (uint8_t)(0xa8u + special),
                                  (uint8_t)(stress_state >> 8));
                    DYNAMIC_WRITE(0u, 0x27u,
                                  (uint8_t)((stress_state & 1u) != 0u ?
                                  0x40u : 0x00u));
                } else {
                    DYNAMIC_WRITE(0u, 0x2au, (uint8_t)(stress_state >> 16));
                    DYNAMIC_WRITE(0u, 0x2bu,
                                  (uint8_t)((stress_state & 1u) != 0u ?
                                  0x80u : 0x00u));
                }
            }
        }
#undef DYNAMIC_WRITE
        if (dac_stream != 0u) {
            uint8_t sample;
            if (dac_stream == 1u) {
                sample = (uint8_t)index;
            } else if (dac_stream == 2u) {
                sample = (index & 1u) != 0u ? 0xffu : 0x00u;
            } else {
                unsigned position = index & 0x1ffu;
                sample = (uint8_t)(position < 256u ? position : 511u - position);
            }
            write_register(
#if defined(GMDJ_TRACE_PORTABLE)
                ym,
#endif
                0u, 0x2au, sample);
        }
        if ((strcmp(profile, "release") == 0 && index == 8192u) ||
            (strcmp(profile, "ssg-release") == 0 && index == 16384u) ||
            (strcmp(profile, "rate-scale-keycode") == 0 &&
             index == 32768u)) {
            write_register(
#if defined(GMDJ_TRACE_PORTABLE)
                ym,
#endif
                0u, 0x28u, 0x00u);
        }
        if (timer_status != 0u) {
            uint8_t control = 0u;
            if (index == 64u) control = 0x1fu;       /* reset A */
            else if (index == 80u) control = 0x2fu;  /* reset B */
            else if (index == 96u) control = 0x0cu;  /* stop both */
            else if (index == 112u) control = 0x3cu; /* reset while stopped */
            else if (index == 128u) control = 0x0fu; /* restart both */
            else if (index == 160u) control = 0x03u; /* disable flag set */
            else if (index == 192u) control = 0x33u; /* reset, still disabled */
            else if (index == 224u) control = 0x0fu; /* enable flag set */
            if (control != 0u) {
                write_register(
#if defined(GMDJ_TRACE_PORTABLE)
                    ym,
#endif
                    0u, 0x27u, control);
            }
        }
#if defined(GMDJ_TRACE_PORTABLE)
        int32_t channels[6];
        int32_t left;
        int32_t right;
        gmdj_ym2612_step(ym, channels, &left, &right);
        printf("%d\n", timer_status != 0u ?
               (int)gmdj_ym2612_status(ym) : left);
#else
        int stereo[2];
        YM2612Update(stereo, 1);
        printf("%d\n", timer_status != 0u ?
               (int)YM2612Read() : stereo[0]);
#endif
    }

#if defined(GMDJ_TRACE_PORTABLE)
    free(memory);
#endif
    return 0;
}

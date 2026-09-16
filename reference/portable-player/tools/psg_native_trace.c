/*
 * Controlled native-counter SN76489 trace generator.
 *
 * Build this file with either GMDJ_TRACE_PORTABLE and src/sn76489.c, or with
 * GMDJ_TRACE_GPGX and a separately supplied Genesis Plus GX psg.c. The
 * external oracle source is deliberately not vendored here.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(GMDJ_TRACE_PORTABLE)
#include "gmdj/sn76489.h"
#elif defined(GMDJ_TRACE_GPGX)
#ifndef GMDJ_GPGX_PSG_SOURCE
#error "GMDJ_GPGX_PSG_SOURCE must name the external psg.c"
#endif
#include GMDJ_GPGX_PSG_SOURCE

void blip_add_delta(blip_t *buffer, unsigned time, int left, int right) {
    (void)buffer;
    (void)time;
    (void)left;
    (void)right;
}

void blip_add_delta_fast(blip_t *buffer, unsigned time,
                         int left, int right) {
    (void)buffer;
    (void)time;
    (void)left;
    (void)right;
}

void gmdj_trace_psg(unsigned clocks, unsigned value) {
    (void)clocks;
    (void)value;
}
#else
#error "select GMDJ_TRACE_PORTABLE or GMDJ_TRACE_GPGX"
#endif

enum { GPGX_PSG_STEP_CLOCKS = 15 * 16 };

static void write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
    gmdj_sn76489 *chip,
#endif
    unsigned tick, uint8_t value) {
#if defined(GMDJ_TRACE_PORTABLE)
    (void)tick;
    gmdj_sn76489_write(chip, value);
#else
    psg_write(tick * GPGX_PSG_STEP_CLOCKS, value);
#endif
}

static void write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
    gmdj_sn76489 *chip,
#endif
    unsigned tick, unsigned channel, unsigned period) {
    write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
        chip,
#endif
        tick, (uint8_t)(0x80u | (channel << 5) | (period & 15u)));
    write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
        chip,
#endif
        tick, (uint8_t)((period >> 4) & 63u));
}

static void write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
    gmdj_sn76489 *chip,
#endif
    unsigned tick, unsigned channel, unsigned attenuation) {
    write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
        chip,
#endif
        tick, (uint8_t)(0x90u | (channel << 5) | (attenuation & 15u)));
}

#if defined(GMDJ_TRACE_GPGX)
static unsigned reference_attenuation(unsigned channel) {
    unsigned index;
    for (index = 0u; index < 16u; ++index) {
        if (psg.chanOut[channel][0] == chanVolume[index]) return index;
    }
    return 255u;
}

static unsigned reference_remaining(unsigned channel, unsigned clocks) {
    int remaining = psg.freqCounter[channel] - (int)clocks;
    if (remaining < 0 || (remaining % GPGX_PSG_STEP_CLOCKS) != 0) {
        return 0xffffffffu;
    }
    return (unsigned)(remaining / GPGX_PSG_STEP_CLOCKS) + 1u;
}
#endif

static void print_state(
#if defined(GMDJ_TRACE_PORTABLE)
    const gmdj_sn76489 *chip,
#endif
    unsigned tick) {
#if defined(GMDJ_TRACE_PORTABLE)
    gmdj_sn76489_state state;
    gmdj_sn76489_get_state(chip, &state);
    printf("%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
           tick,
           state.tone_period[0], state.tone_period[1], state.tone_period[2],
           state.tone_counter[0], state.tone_counter[1], state.tone_counter[2],
           state.tone_level[0], state.tone_level[1], state.tone_level[2],
           state.noise_control, state.noise_lfsr, state.noise_level,
           (unsigned)(state.latched_channel * 2u + state.latched_volume),
           state.volume[0], state.volume[1], state.volume[2], state.volume[3],
           state.noise_polarity);
#else
    unsigned clocks = (tick + 1u) * GPGX_PSG_STEP_CLOCKS;
    printf("%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
           tick,
           (unsigned)psg.regs[0], (unsigned)psg.regs[2],
           (unsigned)psg.regs[4],
           reference_remaining(0u, clocks),
           reference_remaining(1u, clocks),
           reference_remaining(2u, clocks),
           psg.polarity[0] > 0 ? 0u : 1u,
           psg.polarity[1] > 0 ? 0u : 1u,
           psg.polarity[2] > 0 ? 0u : 1u,
           (unsigned)(psg.regs[6] & 7),
           (unsigned)psg.noiseShiftValue,
           (unsigned)(psg.noiseShiftValue & 1),
           (unsigned)psg.latch,
           reference_attenuation(0u), reference_attenuation(1u),
           reference_attenuation(2u), reference_attenuation(3u),
           psg.polarity[3] > 0 ? 1u : 0u);
#endif
}

int main(int argc, char **argv) {
    const char *profile;
    unsigned value;
    unsigned ticks;
    unsigned tick;
#if defined(GMDJ_TRACE_PORTABLE)
    void *memory;
    gmdj_sn76489 *chip;
#endif
    if (argc != 4) {
        fprintf(stderr, "usage: %s PROFILE VALUE TICKS\n", argv[0]);
        return 2;
    }
    profile = argv[1];
    value = (unsigned)strtoul(argv[2], NULL, 10);
    ticks = (unsigned)strtoul(argv[3], NULL, 10);
    if (ticks == 0u || ticks > 10000000u) return 2;

#if defined(GMDJ_TRACE_PORTABLE)
    memory = calloc(1u, gmdj_sn76489_size());
    chip = gmdj_sn76489_init(memory, gmdj_sn76489_size());
    if (chip == NULL) {
        free(memory);
        return 3;
    }
#else
    psg_init(PSG_INTEGRATED);
    psg_reset();
#endif

    if ((strcmp(profile, "tone") == 0 ||
         strcmp(profile, "tone-exhaustive") == 0) && value <= 1023u) {
        write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0u, value);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0u, 0u);
    } else if (strcmp(profile, "tone-attenuation") == 0 && value <= 15u) {
        write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0u, 4u);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0u, value);
    } else if (strcmp(profile, "noise") == 0 && value <= 7u) {
        write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 2u, 5u);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 3u, 0u);
        write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, (uint8_t)(0xe0u | value));
    } else if (strcmp(profile, "noise-attenuation") == 0 && value <= 15u) {
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 3u, value);
        write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0xe4u);
    } else if (strcmp(profile, "latch-reset") == 0 && value == 0u) {
        /* A data-only byte exposes the integrated chip's power-on latch. */
        write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0x05u);
    } else if (strcmp(profile, "dynamic") != 0 || value != 0u) {
        fprintf(stderr, "invalid trace profile or value\n");
#if defined(GMDJ_TRACE_PORTABLE)
        free(memory);
#endif
        return 2;
    } else {
        write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0u, 4u);
        write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 1u, 7u);
        write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 2u, 11u);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0u, 2u);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 1u, 5u);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 2u, 8u);
        write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 3u, 3u);
        write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            0u, 0xe7u);
    }

    for (tick = 0u; tick < ticks; ++tick) {
        if (strcmp(profile, "dynamic") == 0) {
            if (tick == 31u) {
                write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 2u, 0u);
            } else if (tick == 47u) {
                write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 0xe4u);
            } else if (tick == 63u) {
                write_tone_period(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 2u, 3u);
                write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 0xe3u);
            } else if (tick == 95u) {
                write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 0xe0u);
            } else if (tick == 127u) {
                write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 0u, 12u);
                write_volume(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 3u, 9u);
            } else if (tick == 159u) {
                write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 0xcfu);
                write_byte(
#if defined(GMDJ_TRACE_PORTABLE)
                    chip,
#endif
                    tick, 0x01u);
            }
        }
#if defined(GMDJ_TRACE_PORTABLE)
        {
            int32_t outputs[4];
            gmdj_sn76489_step(chip, outputs);
        }
#else
        psg_update((tick + 1u) * GPGX_PSG_STEP_CLOCKS);
#endif
        print_state(
#if defined(GMDJ_TRACE_PORTABLE)
            chip,
#endif
            tick);
    }

#if defined(GMDJ_TRACE_PORTABLE)
    free(memory);
#endif
    return 0;
}

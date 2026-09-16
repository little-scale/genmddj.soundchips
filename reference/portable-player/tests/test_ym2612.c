#include "test.h"

#include "gmdj/ym2612.h"

#include <stdint.h>
#include <stdlib.h>

static gmdj_ym2612 *new_ym(void **memory) {
    *memory = malloc(gmdj_ym2612_size());
    if (*memory == NULL) {
        return NULL;
    }
    return gmdj_ym2612_init(*memory, gmdj_ym2612_size());
}

static int test_reset_state(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    size_t channel;
    size_t op;
    CHECK(ym != NULL);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.dac_data == 0x80u);
    CHECK(state.dac_enabled == 0u);
    for (channel = 0; channel < 6u; ++channel) {
        CHECK(state.channels[channel].pan_left == 0u);
        CHECK(state.channels[channel].pan_right == 0u);
        for (op = 0; op < 4u; ++op) {
            CHECK(state.channels[channel].operators[op].envelope == 1023u);
            CHECK(state.channels[channel].operators[op].envelope_state == GMDJ_YM2612_OFF);
        }
    }
    free(memory);
    return 1;
}

static int test_register_decode_and_slot_order(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x30, 0x71); /* register slot 0 -> logical op 1 */
    gmdj_ym2612_write(ym, 0, 0x34, 0x22); /* register slot 1 -> logical op 3 */
    gmdj_ym2612_write(ym, 0, 0x38, 0x33); /* register slot 2 -> logical op 2 */
    gmdj_ym2612_write(ym, 0, 0x3c, 0x44); /* register slot 3 -> logical op 4 */
    gmdj_ym2612_write(ym, 1, 0x42, 0x55); /* part II channel 6 op 1 TL */
    gmdj_ym2612_get_state(ym, &state);

    CHECK(state.channels[0].operators[0].multiplier == 1u);
    CHECK(state.channels[0].operators[0].detune == 7u);
    CHECK(state.channels[0].operators[2].multiplier == 2u);
    CHECK(state.channels[0].operators[1].multiplier == 3u);
    CHECK(state.channels[0].operators[3].multiplier == 4u);
    CHECK(state.channels[5].operators[0].total_level == 0x55u);
    free(memory);
    return 1;
}

static int test_frequency_and_phase_increment(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x30, 0x01); /* op 1 multiplier 1 */
    gmdj_ym2612_write(ym, 0, 0xa4, 0x22); /* block 4, fnum high 2 */
    gmdj_ym2612_write(ym, 0, 0xa0, 0x84); /* fnum 0x284 = 644 */
    gmdj_ym2612_get_state(ym, &state);

    CHECK(state.channels[0].frequency_number == 644u);
    CHECK(state.channels[0].block == 4u);
    CHECK(state.channels[0].operators[0].phase_increment == (644u << 15));
    free(memory);
    return 1;
}

static int test_key_edges_and_envelope(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t i;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x50, 0x1f); /* op 1 fast attack */
    gmdj_ym2612_write(ym, 0, 0x80, 0x0f); /* op 1 fastest release */
    gmdj_ym2612_write(ym, 0, 0x28, 0x10); /* channel 1, op 1 key on */
    for (i = 0; i < 12u; ++i) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].key_on == 1u);
    CHECK(state.channels[0].operators[0].envelope < 1023u);

    gmdj_ym2612_write(ym, 0, 0x28, 0x00);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].key_on == 0u);
    CHECK(state.channels[0].operators[0].envelope_state == GMDJ_YM2612_RELEASE);
    free(memory);
    return 1;
}

static int test_pan_and_dac(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 1, 0xb6, 0x80); /* channel 6 left only */
    gmdj_ym2612_write(ym, 0, 0x2a, 0xff);
    gmdj_ym2612_write(ym, 0, 0x2b, 0x80);
    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);

    CHECK(state.dac_enabled == 1u);
    CHECK(state.dac_data == 0xffu);
    CHECK(channels[5] == (127 << 6));
    CHECK(left == channels[5] + 6 * 128);
    CHECK(right == 6 * 128);
    free(memory);
    return 1;
}

static int test_six_channel_addressing(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    uint8_t port;
    uint8_t local;
    CHECK(ym != NULL);

    for (port = 0; port < 2u; ++port) {
        for (local = 0; local < 3u; ++local) {
            uint8_t value = (uint8_t)(0xc0u | (port * 3u + local));
            gmdj_ym2612_write(ym, port, (uint8_t)(0xb4u + local), value);
        }
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].fms == 0u);
    CHECK(state.channels[1].fms == 1u);
    CHECK(state.channels[2].fms == 2u);
    CHECK(state.channels[3].fms == 3u);
    CHECK(state.channels[4].fms == 4u);
    CHECK(state.channels[5].fms == 5u);
    free(memory);
    return 1;
}

static int test_shared_frequency_latch(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    CHECK(ym != NULL);

    /* A4-A6 select one shared high latch for the following A0-A2 write. */
    gmdj_ym2612_write(ym, 0, 0xa5, 0x1bu);
    gmdj_ym2612_write(ym, 0, 0xa0, 0x45u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].frequency_number == 0x345u);
    CHECK(state.channels[0].block == 3u);
    free(memory);
    return 1;
}

static int test_channel_three_special_mode(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x32, 1u);
    gmdj_ym2612_write(ym, 0, 0x36, 1u);
    gmdj_ym2612_write(ym, 0, 0x3a, 1u);
    gmdj_ym2612_write(ym, 0, 0x3e, 1u);
    gmdj_ym2612_write(ym, 0, 0xa6, 0x10u);
    gmdj_ym2612_write(ym, 0, 0xa2, 0x44u);
    gmdj_ym2612_write(ym, 0, 0xad, 0x08u);
    gmdj_ym2612_write(ym, 0, 0xa9, 0x11u);
    gmdj_ym2612_write(ym, 0, 0xac, 0x10u);
    gmdj_ym2612_write(ym, 0, 0xa8, 0x22u);
    gmdj_ym2612_write(ym, 0, 0xae, 0x18u);
    gmdj_ym2612_write(ym, 0, 0xaa, 0x33u);
    gmdj_ym2612_write(ym, 0, 0x27, 0x40u);
    gmdj_ym2612_get_state(ym, &state);

    CHECK(state.channels[2].operators[0].phase_increment == (0x11u << 12));
    CHECK(state.channels[2].operators[1].phase_increment == (0x33u << 14));
    CHECK(state.channels[2].operators[2].phase_increment == (0x22u << 13));
    CHECK(state.channels[2].operators[3].phase_increment == (0x44u << 13));
    free(memory);
    return 1;
}

static int test_lfo_and_timers(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x22, 0x0fu);
    for (index = 0; index < 5u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.lfo_phase == 1u);
    gmdj_ym2612_write(ym, 0, 0x22, 0u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.lfo_phase == 0u);

    gmdj_ym2612_write(ym, 0, 0x24, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x25, 2u);
    gmdj_ym2612_write(ym, 0, 0x27, 0x05u);
    gmdj_ym2612_step(ym, channels, &left, &right);
    CHECK((gmdj_ym2612_status(ym) & 1u) == 0u);
    gmdj_ym2612_step(ym, channels, &left, &right);
    CHECK((gmdj_ym2612_status(ym) & 1u) != 0u);
    gmdj_ym2612_write(ym, 0, 0x27, 0x14u);
    CHECK((gmdj_ym2612_status(ym) & 1u) == 0u);

    gmdj_ym2612_write(ym, 0, 0x26, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x27, 0x0au);
    for (index = 0; index < 16u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    CHECK((gmdj_ym2612_status(ym) & 2u) != 0u);
    free(memory);
    return 1;
}

static int test_enabled_lfo_rate_change_preserves_elapsed_time(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x22u, 0x08u);
    for (index = 0u; index < 100u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.lfo_phase == 0u);
    gmdj_ym2612_write(ym, 0, 0x22u, 0x0fu);
    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.lfo_phase == 1u);
    free(memory);
    return 1;
}

static int test_bitwise_lfo_phase_modulation(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x30, 0x01u); /* op 1, multiplier 1 */
    gmdj_ym2612_write(ym, 0, 0xa4, 0x24u); /* block 4, F-number 0x400 */
    gmdj_ym2612_write(ym, 0, 0xa0, 0x00u);
    gmdj_ym2612_write(ym, 0, 0xb4, 0x07u); /* FMS 7 */
    gmdj_ym2612_write(ym, 0, 0x22, 0x0fu); /* fastest global LFO */

    for (index = 0; index < 40u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.lfo_phase == 8u);
    CHECK(state.channels[0].operators[0].phase == 0x50000000u);

    /* PM phase 2 adds 32 to the doubled F-number before block scaling. */
    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].phase == 0x52080000u);
    free(memory);
    return 1;
}

static int test_special_mode_lfo_rounds_fnum_bits_independently(void) {
    static const uint8_t offsets[4] = {0u, 8u, 4u, 12u};
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state before;
    gmdj_ym2612_state after;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    for (index = 0u; index < 4u; ++index) {
        gmdj_ym2612_write(ym, 0, (uint8_t)(0x32u + offsets[index]),
                          (uint8_t)(index + 1u));
    }
    gmdj_ym2612_write(ym, 0, 0xa6u, 0x1bu);
    gmdj_ym2612_write(ym, 0, 0xa2u, 0x8eu);
    gmdj_ym2612_write(ym, 0, 0xacu, 0x13u);
    gmdj_ym2612_write(ym, 0, 0xa8u, 0x40u);
    gmdj_ym2612_write(ym, 0, 0xadu, 0x1bu);
    gmdj_ym2612_write(ym, 0, 0xa9u, 0xa0u);
    gmdj_ym2612_write(ym, 0, 0xaeu, 0x23u);
    gmdj_ym2612_write(ym, 0, 0xaau, 0xf0u);
    gmdj_ym2612_write(ym, 0, 0x27u, 0x40u);
    gmdj_ym2612_write(ym, 0, 0xb6u, 0x03u);
    gmdj_ym2612_write(ym, 0, 0x22u, 0x0fu);

    for (index = 0u; index < 120u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &before);
    CHECK(before.lfo_phase == 24u);
    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &after);
    /* FMS 3 / PM level 6 adds ten quanta to special F-number $3F0.
     * Shifting the assembled seven-bit value would incorrectly add eleven. */
    CHECK(after.channels[2].operators[1].phase -
          before.channels[2].operators[1].phase == 0x03f50000u);
    free(memory);
    return 1;
}

static int test_key_code_detune_table(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    uint32_t base = 0x400u << 15;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x30, 0x11u);
    gmdj_ym2612_write(ym, 0, 0xa4, 0x24u);
    gmdj_ym2612_write(ym, 0, 0xa0, 0x00u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].phase_increment == base + (3u << 12));

    gmdj_ym2612_write(ym, 0, 0x30, 0x51u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].phase_increment == base - (3u << 12));
    free(memory);
    return 1;
}

static int test_mid_note_rate_write_uses_full_key_code_threshold(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    CHECK(ym != NULL);

    /* Block 3 / F-number $200 has key code 12. A two-bit F-number shortcut
     * incorrectly produces 13 in this threshold region. */
    gmdj_ym2612_write(ym, 0, 0xa4u, 0x1au);
    gmdj_ym2612_write(ym, 0, 0xa0u, 0x00u);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    gmdj_ym2612_write(ym, 0, 0x5cu, 0xc5u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].effective_rate == 22u);
    free(memory);
    return 1;
}

static int test_decay_transition_keeps_overshoot_and_sl_write_is_immediate(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x5cu, 0xdfu);
    gmdj_ym2612_write(ym, 0, 0x6cu, 0x01u);
    gmdj_ym2612_write(ym, 0, 0x8cu, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    for (index = 0u; index < 65536u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
        gmdj_ym2612_get_state(ym, &state);
        if (state.channels[0].operators[3].envelope == 1u) {
            break;
        }
    }
    CHECK(index < 65536u);
    gmdj_ym2612_write(ym, 0, 0x6cu, 0x1fu);
    for (index = 0u; index < 1024u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
        gmdj_ym2612_get_state(ym, &state);
        if (state.channels[0].operators[3].envelope_state ==
            GMDJ_YM2612_SUSTAIN) {
            break;
        }
    }
    CHECK(index < 1024u);
    CHECK(state.channels[0].operators[3].envelope > 32u);

    gmdj_ym2612_write(ym, 0, 0x28u, 0x00u);
    gmdj_ym2612_write(ym, 0, 0x8cu, 0x8fu);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].envelope_state == GMDJ_YM2612_DECAY);
    gmdj_ym2612_write(ym, 0, 0x8cu, 0x0fu);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].envelope_state == GMDJ_YM2612_SUSTAIN);
    free(memory);
    return 1;
}

static int test_slow_attack_enters_sustain_directly_at_zero_level(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x5cu, 0x59u);
    gmdj_ym2612_write(ym, 0, 0x8cu, 0x0fu);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    for (index = 0u; index < 65536u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
        gmdj_ym2612_get_state(ym, &state);
        if (state.channels[0].operators[3].envelope_state !=
            GMDJ_YM2612_ATTACK) {
            break;
        }
    }
    CHECK(index < 65536u);
    CHECK(state.channels[0].operators[3].envelope == 0u);
    CHECK(state.channels[0].operators[3].envelope_state ==
          GMDJ_YM2612_SUSTAIN);
    free(memory);
    return 1;
}

static int test_attack_rate_boundary_and_live_blocking(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    /* Block 7 / F-number $7FF gives key code 31. AR 15 therefore has
     * effective rate 61 and must use increment 8, not the instant row. */
    gmdj_ym2612_write(ym, 0, 0xa4u, 0x3fu);
    gmdj_ym2612_write(ym, 0, 0xa0u, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x5cu, 0xcfu);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    for (index = 0u; index < 3u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].effective_rate == 61u);
    CHECK(state.channels[0].operators[3].envelope == 511u);
    CHECK(state.channels[0].operators[3].envelope_state == GMDJ_YM2612_ATTACK);

    /* Crossing to an effective rate of 62 via a live write blocks the
     * in-progress attack. Only a subsequent key-on may make it instant. */
    gmdj_ym2612_write(ym, 0, 0x28u, 0x00u);
    gmdj_ym2612_reset(ym);
    gmdj_ym2612_write(ym, 0, 0xa4u, 0x3cu);
    gmdj_ym2612_write(ym, 0, 0xa0u, 0x00u);
    gmdj_ym2612_write(ym, 0, 0x5cu, 0xc1u);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    gmdj_ym2612_write(ym, 0, 0x5cu, 0xd0u);
    for (index = 0u; index < 96u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].effective_rate == 62u);
    CHECK(state.channels[0].operators[3].envelope == 1023u);
    CHECK(state.channels[0].operators[3].envelope_state == GMDJ_YM2612_ATTACK);
    free(memory);
    return 1;
}

static int test_envelope_counter_wrap_skips_zero(void) {
    void *memory = malloc(gmdj_ym2612_size());
    gmdj_ym2612 *ym = gmdj_ym2612_init(memory, gmdj_ym2612_size());
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t sample;
    CHECK(memory != NULL);
    CHECK(ym != NULL);
    for (sample = 0u; sample < 4096u * 3u; ++sample) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.envelope_counter == 1u);
    free(memory);
    return 1;
}

static int test_ssg_envelope_hold_and_alternate(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x50, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x60, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x80, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x90, 0x0bu);
    gmdj_ym2612_write(ym, 0, 0x28, 0x10u);
    for (index = 0; index < 1000u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].ssg_holding == 1u);
    CHECK(state.channels[0].operators[0].ssg_inverted == 1u);
    CHECK(state.channels[0].operators[0].effective_envelope == 0u);

    gmdj_ym2612_write(ym, 0, 0x28, 0u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].ssg_holding == 0u);
    CHECK(state.channels[0].operators[0].envelope_state == GMDJ_YM2612_RELEASE);
    free(memory);
    return 1;
}

static int test_ssg_envelope_silent_hold(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x50, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x60, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x80, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x90, 0x09u);
    gmdj_ym2612_write(ym, 0, 0x28, 0x10u);
    for (index = 0; index < 1000u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].ssg_holding == 1u);
    CHECK(state.channels[0].operators[0].ssg_inverted == 0u);
    CHECK(state.channels[0].operators[0].effective_envelope == 1023u);
    free(memory);
    return 1;
}

static int test_ssg_slow_attack_transitions_before_each_sample(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x50u, 0x06u);
    gmdj_ym2612_write(ym, 0, 0x60u, 0x07u);
    gmdj_ym2612_write(ym, 0, 0x70u, 0x05u);
    gmdj_ym2612_write(ym, 0, 0x80u, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x90u, 0x0au);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x10u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].envelope == 1023u);
    CHECK(state.channels[0].operators[0].ssg_inverted == 0u);

    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].ssg_inverted == 1u);
    CHECK(state.channels[0].operators[0].envelope_state ==
          GMDJ_YM2612_ATTACK);
    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].ssg_inverted == 0u);

    /* HOLD is only effective after attack. It must not freeze a slow attack
     * merely because its initial attenuation is above the SSG threshold. */
    gmdj_ym2612_write(ym, 0, 0x28u, 0x00u);
    gmdj_ym2612_write(ym, 0, 0x90u, 0x0bu);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x10u);
    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].ssg_holding == 0u);
    CHECK(state.channels[0].operators[0].envelope_state ==
          GMDJ_YM2612_ATTACK);
    free(memory);
    return 1;
}

static int test_ssg_key_off_converts_inverted_attenuation(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x50u, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x80u, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x90u, 0x0cu);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x10u);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x00u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[0].envelope == 1023u);
    CHECK(state.channels[0].operators[0].envelope_state == GMDJ_YM2612_OFF);
    CHECK(state.channels[0].operators[0].ssg_inverted == 0u);
    free(memory);
    return 1;
}

static int test_ssg_shape_write_cannot_invert_silent_off_state(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x5cu, 0x5fu);
    gmdj_ym2612_write(ym, 0, 0x8cu, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x9cu, 0x08u);
    gmdj_ym2612_write(ym, 0, 0x28u, 0xf0u);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x00u);
    /* A shape rewrite can set the inversion latch while release is active.
     * OFF nevertheless always means maximum attenuation. */
    gmdj_ym2612_write(ym, 0, 0x9cu, 0x0cu);
    for (index = 0u; index < 16384u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
    }
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].envelope_state == GMDJ_YM2612_OFF);
    CHECK(state.channels[0].operators[3].effective_envelope == 1023u);
    free(memory);
    return 1;
}

static int test_ssg_shape_write_preserves_raw_inversion_latch(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    size_t index;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x5cu, 0xdfu);
    gmdj_ym2612_write(ym, 0, 0x6cu, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x7cu, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x8cu, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x9cu, 0x0au);
    gmdj_ym2612_write(ym, 0, 0x28u, 0x80u);
    for (index = 0u; index < 4096u; ++index) {
        gmdj_ym2612_step(ym, channels, &left, &right);
        gmdj_ym2612_get_state(ym, &state);
        if (state.channels[0].operators[3].ssg_inverted != 0u) {
            break;
        }
    }
    CHECK(index < 4096u);
    gmdj_ym2612_write(ym, 0, 0x9cu, 0x08u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].ssg_inverted == 1u);
    gmdj_ym2612_write(ym, 0, 0x9cu, 0x0cu);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[0].operators[3].ssg_inverted == 0u);
    free(memory);
    return 1;
}

static int test_csm_post_sample_key_timing(void) {
    void *memory;
    gmdj_ym2612 *ym = new_ym(&memory);
    gmdj_ym2612_state state;
    int32_t channels[6];
    int32_t left;
    int32_t right;
    uint32_t first_phase;
    CHECK(ym != NULL);

    gmdj_ym2612_write(ym, 0, 0x3e, 0x01u);
    gmdj_ym2612_write(ym, 0, 0x52, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0x5e, 0x1fu);
    gmdj_ym2612_write(ym, 0, 0xa6, 0x1bu);
    gmdj_ym2612_write(ym, 0, 0xa2, 0x8eu);
    gmdj_ym2612_write(ym, 0, 0x24, 0xffu);
    gmdj_ym2612_write(ym, 0, 0x25, 0x03u); /* period one */
    gmdj_ym2612_write(ym, 0, 0x27, 0x85u);

    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[2].operators[3].phase == 0u);
    CHECK(state.channels[2].operators[3].envelope_state != GMDJ_YM2612_OFF);

    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    first_phase = state.channels[2].operators[3].phase;
    CHECK(first_phase != 0u);

    gmdj_ym2612_step(ym, channels, &left, &right);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[2].operators[3].phase == first_phase * 2u);
    CHECK(state.channels[2].operators[3].envelope_state != GMDJ_YM2612_RELEASE);

    gmdj_ym2612_write(ym, 0, 0x27, 0x00u);
    gmdj_ym2612_get_state(ym, &state);
    CHECK(state.channels[2].operators[3].envelope_state == GMDJ_YM2612_RELEASE);
    free(memory);
    return 1;
}

int main(void) {
    RUN(test_reset_state);
    RUN(test_register_decode_and_slot_order);
    RUN(test_frequency_and_phase_increment);
    RUN(test_key_edges_and_envelope);
    RUN(test_pan_and_dac);
    RUN(test_six_channel_addressing);
    RUN(test_shared_frequency_latch);
    RUN(test_channel_three_special_mode);
    RUN(test_lfo_and_timers);
    RUN(test_enabled_lfo_rate_change_preserves_elapsed_time);
    RUN(test_bitwise_lfo_phase_modulation);
    RUN(test_special_mode_lfo_rounds_fnum_bits_independently);
    RUN(test_key_code_detune_table);
    RUN(test_mid_note_rate_write_uses_full_key_code_threshold);
    RUN(test_decay_transition_keeps_overshoot_and_sl_write_is_immediate);
    RUN(test_slow_attack_enters_sustain_directly_at_zero_level);
    RUN(test_attack_rate_boundary_and_live_blocking);
    RUN(test_envelope_counter_wrap_skips_zero);
    RUN(test_ssg_envelope_hold_and_alternate);
    RUN(test_ssg_envelope_silent_hold);
    RUN(test_ssg_slow_attack_transitions_before_each_sample);
    RUN(test_ssg_key_off_converts_inverted_attenuation);
    RUN(test_ssg_shape_write_cannot_invert_silent_off_state);
    RUN(test_ssg_shape_write_preserves_raw_inversion_latch);
    RUN(test_csm_post_sample_key_timing);
    return EXIT_SUCCESS;
}

#include "test.h"

#include "gmdj/sn76489.h"

#include <stdint.h>
#include <stdlib.h>

static gmdj_sn76489 *new_psg(void **memory) {
    *memory = malloc(gmdj_sn76489_size());
    if (*memory == NULL) {
        return NULL;
    }
    return gmdj_sn76489_init(*memory, gmdj_sn76489_size());
}

static int test_reset_state(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    size_t channel;
    CHECK(psg != NULL);
    gmdj_sn76489_get_state(psg, &state);
    for (channel = 0; channel < 4u; ++channel) {
        CHECK(state.volume[channel] == 15u);
    }
    CHECK(state.noise_lfsr == 0x8000u);
    CHECK(state.noise_counter == 0u);
    CHECK(state.noise_polarity == 0u);
    CHECK(state.latched_channel == 1u);
    CHECK(state.latched_volume == 1u);
    free(memory);
    return 1;
}

static int test_latch_and_data_writes(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    CHECK(psg != NULL);

    gmdj_sn76489_write(psg, 0x85u); /* tone 0 low nibble */
    gmdj_sn76489_write(psg, 0x12u); /* tone 0 high six bits */
    gmdj_sn76489_write(psg, 0xb3u); /* channel 1 volume */
    gmdj_sn76489_write(psg, 0x0au); /* data byte updates latched volume */
    gmdj_sn76489_get_state(psg, &state);

    CHECK(state.tone_period[0] == 0x0125u);
    CHECK(state.volume[1] == 10u);
    CHECK(state.latched_channel == 1u);
    CHECK(state.latched_volume == 1u);
    free(memory);
    return 1;
}

static int test_integrated_power_on_latch(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    CHECK(psg != NULL);

    /* The 315-5313-compatible power-on latch is tone channel 2's
     * attenuation register (register index 3), not tone 1 frequency. */
    gmdj_sn76489_write(psg, 0x05u);
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.volume[1] == 5u);
    CHECK(state.tone_period[0] == 0u);
    CHECK(state.latched_channel == 1u);
    CHECK(state.latched_volume == 1u);
    free(memory);
    return 1;
}

static int test_tone_period_and_output(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    int32_t channels[4];
    int32_t samples[9];
    size_t i;
    CHECK(psg != NULL);

    gmdj_sn76489_write(psg, 0x84u); /* tone 0 period = 4 */
    gmdj_sn76489_write(psg, 0x00u);
    gmdj_sn76489_write(psg, 0x90u); /* tone 0 full volume */
    for (i = 0; i < 9u; ++i) {
        gmdj_sn76489_step(psg, channels);
        samples[i] = channels[0];
    }

    CHECK(samples[0] < 0);
    CHECK(samples[1] == samples[0]);
    CHECK(samples[3] == samples[0]);
    CHECK(samples[4] > 0);
    CHECK(samples[7] == samples[4]);
    CHECK(samples[8] < 0);
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.tone_counter[0] == 4u);
    free(memory);
    return 1;
}

static int test_period_zero_reload(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    int32_t channels[4];
    CHECK(psg != NULL);

    gmdj_sn76489_write(psg, 0x80u);
    gmdj_sn76489_write(psg, 0x00u);
    gmdj_sn76489_step(psg, channels);
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.tone_period[0] == 0u);
    CHECK(state.tone_counter[0] == 1u);
    free(memory);
    return 1;
}

static int test_volume_curve_and_mute(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    int32_t channels[4];
    int32_t previous = 32768;
    uint8_t level;
    CHECK(psg != NULL);

    for (level = 0; level < 16u; ++level) {
        int32_t magnitude;
        gmdj_sn76489_write(psg, (uint8_t)(0x90u | level));
        gmdj_sn76489_step(psg, channels);
        magnitude = channels[0] < 0 ? -channels[0] : channels[0];
        CHECK(magnitude <= previous);
        previous = magnitude;
    }
    CHECK(previous == 0);
    free(memory);
    return 1;
}

static int test_noise_control_and_shift(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    int32_t channels[4];
    size_t i;
    CHECK(psg != NULL);

    gmdj_sn76489_write(psg, 0xe4u); /* white noise, input-clock / 512 */
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.noise_control == 4u);
    CHECK(state.noise_lfsr == 0x8000u);
    gmdj_sn76489_step(psg, channels);
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.noise_lfsr == 0x4000u);
    CHECK(state.noise_counter == 16u);
    CHECK(state.noise_polarity == 1u);
    for (i = 0; i < 31u; ++i) {
        gmdj_sn76489_step(psg, channels);
    }
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.noise_lfsr == 0x4000u);
    gmdj_sn76489_step(psg, channels);
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.noise_lfsr == 0x2000u);

    gmdj_sn76489_write(psg, 0xe0u); /* periodic noise resets the LFSR */
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.noise_lfsr == 0x8000u);
    CHECK(state.noise_control == 0u);
    free(memory);
    return 1;
}

static int test_tone_three_clocks_noise(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state state;
    int32_t channels[4];
    size_t i;
    CHECK(psg != NULL);

    gmdj_sn76489_write(psg, 0xc1u); /* tone 2 period = 1 */
    gmdj_sn76489_write(psg, 0x00u);
    gmdj_sn76489_write(psg, 0xe3u); /* periodic noise clocked by tone 2 */
    for (i = 0; i < 2u; ++i) {
        gmdj_sn76489_step(psg, channels);
    }
    gmdj_sn76489_get_state(psg, &state);
    CHECK(state.noise_lfsr == 0x4000u);
    free(memory);
    return 1;
}

static int test_noise_control_preserves_divider_phase(void) {
    void *memory;
    gmdj_sn76489 *psg = new_psg(&memory);
    gmdj_sn76489_state before;
    gmdj_sn76489_state after;
    int32_t channels[4];
    size_t i;
    CHECK(psg != NULL);

    gmdj_sn76489_write(psg, 0xe4u);
    for (i = 0u; i < 5u; ++i) {
        gmdj_sn76489_step(psg, channels);
    }
    gmdj_sn76489_get_state(psg, &before);
    gmdj_sn76489_write(psg, 0xe1u);
    gmdj_sn76489_get_state(psg, &after);
    CHECK(after.noise_counter == before.noise_counter);
    CHECK(after.noise_polarity == before.noise_polarity);
    CHECK(after.noise_lfsr == 0x8000u);

    gmdj_sn76489_write(psg, 0xc7u);
    gmdj_sn76489_write(psg, 0x00u);
    gmdj_sn76489_step(psg, channels);
    gmdj_sn76489_get_state(psg, &before);
    gmdj_sn76489_write(psg, 0xe3u);
    gmdj_sn76489_get_state(psg, &after);
    CHECK(after.noise_counter == before.tone_counter[2]);
    CHECK(after.noise_polarity == before.noise_polarity);
    free(memory);
    return 1;
}

int main(void) {
    RUN(test_reset_state);
    RUN(test_latch_and_data_writes);
    RUN(test_integrated_power_on_latch);
    RUN(test_tone_period_and_output);
    RUN(test_period_zero_reload);
    RUN(test_volume_curve_and_mute);
    RUN(test_noise_control_and_shift);
    RUN(test_tone_three_clocks_noise);
    RUN(test_noise_control_preserves_divider_phase);
    return EXIT_SUCCESS;
}

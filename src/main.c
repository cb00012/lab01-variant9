#include "board.h"

#define BUTTON_TOTAL 4UL
#define COLOR_BUTTON_TOTAL 3UL
#define DEBOUNCE_MS 25UL

/* Visible in STMViewer through the ELF symbol table. */
volatile uint32_t g_millis = 0UL;
volatile uint32_t g_mapping_mode = 0UL;
volatile uint32_t g_button_mask = 0UL;
volatile uint32_t g_color_mask = 0UL;
volatile uint32_t g_last_button = 0UL;
volatile uint32_t g_event_counter = 0UL;

typedef struct {
    bool stable;
    bool candidate;
    uint32_t candidate_since;
} debounce_t;

void SysTick_Handler(void)
{
    ++g_millis;
}

static bool debounce_update(debounce_t *state, bool raw, uint32_t now)
{
    bool pressed_edge = false;

    if (raw != state->candidate) {
        state->candidate = raw;
        state->candidate_since = now;
    }

    if ((state->candidate != state->stable) &&
        ((uint32_t)(now - state->candidate_since) >= DEBOUNCE_MS)) {
        state->stable = state->candidate;
        pressed_edge = state->stable;
    }

    return pressed_edge;
}

static uint32_t color_for_button(uint32_t button, uint32_t mode)
{
    /* mode 0: G,B,R; mode 1: R,G,B; mode 2: B,R,G. */
    return (button + 3UL - mode) % 3UL;
}

int main(void)
{
    debounce_t buttons[BUTTON_TOTAL] = {0};
    uint32_t last_poll = 0UL;
    uint32_t previous_color_mask = UINT32_MAX;

    board_init();

    if (SysTick_Config(SystemCoreClock / 1000UL) != 0UL) {
        for (;;) {
            /* Invalid system clock configuration. */
        }
    }

    for (;;) {
        const uint32_t now = g_millis;
        if (now == last_poll) {
            continue;
        }
        last_poll = now;

        for (uint32_t i = 0UL; i < BUTTON_TOTAL; ++i) {
            const bool edge = debounce_update(&buttons[i],
                                              board_button_pressed(i), now);
            if (edge) {
                g_last_button = i + 1UL;
                ++g_event_counter;
                if (i == 3UL) {
                    g_mapping_mode = (g_mapping_mode + 1UL) % 3UL;
                    board_set_mode_leds(g_mapping_mode);
                }
            }
        }

        g_button_mask = 0UL;
        g_color_mask = 0UL;
        for (uint32_t i = 0UL; i < BUTTON_TOTAL; ++i) {
            if (buttons[i].stable) {
                g_button_mask |= 1UL << i;
            }
        }

        for (uint32_t i = 0UL; i < COLOR_BUTTON_TOTAL; ++i) {
            if (buttons[i].stable) {
                g_color_mask |= 1UL << color_for_button(i, g_mapping_mode);
            }
        }

        if (g_color_mask != previous_color_mask) {
            previous_color_mask = g_color_mask;
            board_set_color_leds(g_color_mask);
        }
    }
}

#include "bsp/board.h"
#include "hardware/gpio.h"
#include "pico/time.h"
#include "tusb.h"

#include <stdbool.h>
#include <string.h>

#include "buttons_config.h"

#define REPORT_INTERVAL_MS 1

#ifndef BUTTON_ACTIVE_STATE_LOW
#define BUTTON_ACTIVE_STATE_LOW 1
#endif

#ifndef BUTTON_SAMPLE_INTERVAL_US
#define BUTTON_SAMPLE_INTERVAL_US 200
#endif

#ifndef BUTTON_DEBOUNCE_STABLE_COUNT
#define BUTTON_DEBOUNCE_STABLE_COUNT 3
#endif

#ifndef BUTTON_ENABLE_PULLUP
#define BUTTON_ENABLE_PULLUP 1
#endif

#ifndef BUTTON_ENABLE_PULLDOWN
#define BUTTON_ENABLE_PULLDOWN 0
#endif

#if BUTTON_ENABLE_PULLUP && BUTTON_ENABLE_PULLDOWN
#error "Only one of BUTTON_ENABLE_PULLUP or BUTTON_ENABLE_PULLDOWN can be enabled at a time."
#endif

#if BUTTON_DEBOUNCE_STABLE_COUNT < 1
#error "BUTTON_DEBOUNCE_STABLE_COUNT must be at least 1."
#endif

#define STARTUP_PHASE_DURATION_MS 1000u
#define STARTUP_TOTAL_PHASES 6u

typedef struct
{
    bool active;
    uint8_t phase;
    uint32_t last_transition_ms;
} startup_sequence_t;

static hid_gamepad_report_t gamepad_report[NUM_GAMEPADS];
static uint16_t debounced_mask[NUM_GAMEPADS];
static uint16_t candidate_mask[NUM_GAMEPADS];
static uint8_t debounce_counter[NUM_GAMEPADS][NUM_BUTTONS_PER_GAMEPAD];
static startup_sequence_t startup_state[NUM_GAMEPADS];

static void init_button_inputs(void);
static void poll_buttons_fast(void);
static void apply_startup_sequence(void);
static void hid_task(void);
static inline bool button_is_active(uint8_t pin);

int main(void)
{
    board_init();
    tusb_init();

    memset(gamepad_report, 0, sizeof(gamepad_report));
    for (int i = 0; i < NUM_GAMEPADS; i++)
    {
        gamepad_report[i].hat = GAMEPAD_HAT_CENTERED;
    }

    init_button_inputs();

    while (1)
    {
        tud_task();
        poll_buttons_fast();
        apply_startup_sequence();
        hid_task();
    }
}

static void init_button_inputs(void)
{
    uint32_t now_ms = board_millis();

    for (int i = 0; i < NUM_GAMEPADS; i++)
    {
        uint16_t initial_mask = 0;

        for (int b = 0; b < NUM_BUTTONS_PER_GAMEPAD; b++)
        {
            uint8_t pin = gamepad_pins[i][b];

            if (pin == 0xFF)
            {
                debounce_counter[i][b] = 0;
                continue;
            }

            gpio_init(pin);
            gpio_set_dir(pin, GPIO_IN);

            if (BUTTON_ENABLE_PULLUP)
            {
                gpio_pull_up(pin);
            }
            else if (BUTTON_ENABLE_PULLDOWN)
            {
                gpio_pull_down(pin);
            }

            bool active = button_is_active(pin);
            if (active)
            {
                initial_mask |= (1u << b);
            }
            debounce_counter[i][b] = 0;
        }

        debounced_mask[i] = initial_mask;
        candidate_mask[i] = initial_mask;
        gamepad_report[i].buttons = initial_mask;

        startup_state[i].active = true;
        startup_state[i].phase = 0;
        startup_state[i].last_transition_ms = now_ms;
    }
}

static inline bool button_is_active(uint8_t pin)
{
    bool level = gpio_get(pin);
#if BUTTON_ACTIVE_STATE_LOW
    return !level;
#else
    return level;
#endif
}

static void poll_buttons_fast(void)
{
    static uint32_t last_sample_us = 0;
    uint32_t now = time_us_32();

    if ((uint32_t)(now - last_sample_us) < BUTTON_SAMPLE_INTERVAL_US)
    {
        return;
    }
    last_sample_us = now;

    for (int i = 0; i < NUM_GAMEPADS; i++)
    {
        uint16_t stable_mask = debounced_mask[i];

        for (int b = 0; b < NUM_BUTTONS_PER_GAMEPAD; b++)
        {
            uint8_t pin = gamepad_pins[i][b];

            if (pin == 0xFF)
            {
                continue;
            }

            bool active = button_is_active(pin);
            uint16_t mask = (1u << b);
            bool stable_bit = (stable_mask & mask) != 0;
            bool candidate_bit = (candidate_mask[i] & mask) != 0;

            if (active == stable_bit)
            {
                candidate_mask[i] = (candidate_mask[i] & ~mask) | (active ? mask : 0u);
                debounce_counter[i][b] = 0;
                continue;
            }

            if (active != candidate_bit)
            {
                candidate_mask[i] = (candidate_mask[i] & ~mask) | (active ? mask : 0u);
                debounce_counter[i][b] = 1;
                continue;
            }

            if (debounce_counter[i][b] + 1u >= BUTTON_DEBOUNCE_STABLE_COUNT)
            {
                stable_mask = (stable_mask & ~mask) | (active ? mask : 0u);
                debounce_counter[i][b] = 0;
            }
            else
            {
                debounce_counter[i][b]++;
            }
        }

        debounced_mask[i] = stable_mask;
        gamepad_report[i].buttons = stable_mask;
    }
}

static void apply_startup_sequence(void)
{
    uint32_t now_ms = board_millis();

    for (int i = 0; i < NUM_GAMEPADS; i++)
    {
        if (!startup_state[i].active)
        {
            continue;
        }

        uint32_t elapsed = now_ms - startup_state[i].last_transition_ms;

        if (elapsed >= STARTUP_PHASE_DURATION_MS)
        {
            uint32_t steps = elapsed / STARTUP_PHASE_DURATION_MS;
            startup_state[i].phase += (uint8_t)steps;
            startup_state[i].last_transition_ms += steps * STARTUP_PHASE_DURATION_MS;

            if (startup_state[i].phase >= STARTUP_TOTAL_PHASES)
            {
                startup_state[i].active = false;
                gamepad_report[i].buttons = debounced_mask[i];
                continue;
            }
        }

        bool pressed = ((startup_state[i].phase % 2u) == 0u);
        uint16_t base_mask = debounced_mask[i] & ~BTN_MASK(BTN_HOME);

        if (pressed)
        {
            base_mask |= BTN_MASK(BTN_HOME);
        }

        gamepad_report[i].buttons = base_mask;
    }
}

static void send_hid_report(uint8_t report_id)
{
    // skip if hid is not ready yet
    if (!tud_hid_ready()) return;

    switch (report_id)
    {
        case REPORT_ID_GAMEPAD1:
            tud_hid_report(REPORT_ID_GAMEPAD1, &gamepad_report[0], sizeof(hid_gamepad_report_t));
            break;

        case REPORT_ID_GAMEPAD2:
            tud_hid_report(REPORT_ID_GAMEPAD2, &gamepad_report[1], sizeof(hid_gamepad_report_t));
            break;

        default: break;
    }
}

void hid_task(void)
{
    // Poll every 1ms
    const uint32_t interval_ms = REPORT_INTERVAL_MS;
    static uint32_t start_ms = 0;

    if ( board_millis() - start_ms < interval_ms) return; // not enough time
    start_ms += interval_ms;

    // Send the 1st of report chain, the rest will be sent by tud_hid_report_complete_cb()
    send_hid_report(REPORT_ID_GAMEPAD1);
}

// Invoked when sent REPORT successfully to host
// Application can use this to send the next report
// Note: For composite reports, report[0] is report ID
void tud_hid_report_complete_cb(uint8_t instance, uint8_t const* report, uint16_t len)
{
  (void) instance;
  (void) len;

  uint8_t next_report_id = report[0] + 1u;

  if (next_report_id <= NUM_GAMEPADS) // Check against NUM_GAMEPADS (which is 2)
  {
    send_hid_report(next_report_id);
  }
}
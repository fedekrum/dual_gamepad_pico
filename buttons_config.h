#pragma once

#include <stdint.h>

// Number of separate gamepads exposed over USB
#define NUM_GAMEPADS 2

// HID report IDs for each gamepad interface
#define REPORT_ID_GAMEPAD1 1
#define REPORT_ID_GAMEPAD2 2

// Input configuration
#define BUTTON_ACTIVE_STATE_LOW 1
#define BUTTON_SAMPLE_INTERVAL_US 200
#define BUTTON_DEBOUNCE_STABLE_COUNT 3
#define BUTTON_ENABLE_PULLUP 1
#define BUTTON_ENABLE_PULLDOWN 0

// Logical buttons per gamepad
typedef enum
{
    BTN_UP = 0,
    BTN_DOWN,
    BTN_LEFT,
    BTN_RIGHT,
    BTN_A,
    BTN_B,
    BTN_C,
    BTN_X,
    BTN_Y,
    BTN_Z,
    BTN_SELECT,
    BTN_START,
    BTN_HOME, // Extra useful button
    BTN_COUNT
} button_id_t;

#define NUM_BUTTONS_PER_GAMEPAD BTN_COUNT

// Helper macro to get bit mask for a given button id
#define BTN_MASK(id) (1u << (id))

// Example GPIO mapping for Raspberry Pi Pico.
// Edit these as needed for your wiring.
// Use 0xFF to mark "unwired / unused".
static const uint8_t gamepad_pins[NUM_GAMEPADS][BTN_COUNT] = {
    // Gamepad 0 (Player 1)
    {
        0,  // UP
        1,  // DOWN
        2,  // LEFT
        3,  // RIGHT
        4,  // A
        5,  // B
        6,  // C
        7,  // X
        8,  // Y
        9,  // Z
        10, // SELECT
        11, // START
        12  // HOME
    },
    // Gamepad 1 (Player 2)
    {
        13, // UP
        14, // DOWN
        15, // LEFT
        16, // RIGHT
        17, // A
        18, // B
        19, // C
        20, // X
        21, // Y
        22, // Z
        26, // SELECT
        27, // START
        28  // HOME
    }};
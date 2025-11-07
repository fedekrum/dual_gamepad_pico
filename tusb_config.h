#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

#ifdef __cplusplus
extern "C"
{
#endif

// Board specific configuration
#define CFG_TUSB_MCU OPT_MCU_RP2040

// RHPort number used for device
#define BOARD_TUD_RHPORT 0

// RHPort max operational speed
#define BOARD_TUD_MAX_SPEED OPT_MODE_FULL_SPEED

// Device mode with full speed
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)

// EP0 max packet size
#define CFG_TUD_ENDPOINT0_SIZE 64

// Device class configuration
#define CFG_TUD_HID 1
#define CFG_TUD_CDC 0
#define CFG_TUD_MSC 0
#define CFG_TUD_MIDI 0
#define CFG_TUD_VENDOR 0

// HID buffer size should be enough for both gamepads
#define CFG_TUD_HID_EP_BUFSIZE 16

#ifdef __cplusplus
}
#endif

#endif /* _TUSB_CONFIG_H_ */

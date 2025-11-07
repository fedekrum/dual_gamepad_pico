#include "tusb.h"
#include "buttons_config.h"

//--------------------------------------------------------------------//
// Device descriptor
//--------------------------------------------------------------------//

#define TUD_HID_REPORT_DESC_GAMEPAD_B(...) \
  HID_USAGE_PAGE ( HID_USAGE_PAGE_DESKTOP     )                 , \
  HID_USAGE      ( HID_USAGE_DESKTOP_GAMEPAD  )                 , \
  HID_COLLECTION ( HID_COLLECTION_APPLICATION )                 , \
    /* Report ID if any */\
    __VA_ARGS__ \
    /* 8 bit X, Y, Z, Rz, Rx, Ry (min -127, max 127 ) */ \
    HID_USAGE_PAGE     ( HID_USAGE_PAGE_DESKTOP                 ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_X                    ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_Y                    ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_Z                    ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_RZ                   ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_RX                   ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_RY                   ) , \
    HID_LOGICAL_MIN    ( 0x81                                   ) , \
    HID_LOGICAL_MAX    ( 0x7f                                   ) , \
    HID_REPORT_COUNT   ( 6                                      ) , \
    HID_REPORT_SIZE    ( 8                                      ) , \
    HID_INPUT          ( HID_DATA | HID_VARIABLE | HID_ABSOLUTE ) , \
    /* 8 bit DPad/Hat Button Map  */ \
    HID_USAGE_PAGE     ( HID_USAGE_PAGE_DESKTOP                 ) , \
    HID_USAGE          ( HID_USAGE_DESKTOP_HAT_SWITCH           ) , \
    HID_LOGICAL_MIN    ( 1                                      ) , \
    HID_LOGICAL_MAX    ( 8                                      ) , \
    HID_PHYSICAL_MIN   ( 0                                      ) , \
    HID_PHYSICAL_MAX_N ( 315, 2                                 ) , \
    HID_REPORT_COUNT   ( 1                                      ) , \
    HID_REPORT_SIZE    ( 8                                      ) , \
    HID_INPUT          ( HID_DATA | HID_VARIABLE | HID_ABSOLUTE ) , \
    /* 32 bit Button Map */ \
    HID_USAGE_PAGE     ( HID_USAGE_PAGE_BUTTON                  ) , \
    HID_USAGE_MIN      ( 1                                      ) , \
    HID_USAGE_MAX      ( 32                                     ) , \
    HID_LOGICAL_MIN    ( 0                                      ) , \
    HID_LOGICAL_MAX    ( 1                                      ) , \
    HID_REPORT_COUNT   ( 32                                     ) , \
    HID_REPORT_SIZE    ( 1                                      ) , \
    HID_INPUT          ( HID_DATA | HID_VARIABLE | HID_ABSOLUTE ) , \
    /* Dummy Vendor-Defined Usage */ \
    HID_USAGE_PAGE_N   ( HID_USAGE_PAGE_VENDOR, 2               ) , \
    HID_USAGE          ( 0x01                                   ) , \
    HID_LOGICAL_MIN    ( 0                                      ) , \
    HID_LOGICAL_MAX    ( 1                                      ) , \
    HID_REPORT_COUNT   ( 1                                      ) , \
    HID_REPORT_SIZE    ( 1                                      ) , \
    HID_INPUT          ( HID_CONSTANT | HID_VARIABLE | HID_ABSOLUTE ) , \
  HID_COLLECTION_END

#define USB_VID 0xCafe
#define USB_PID 0x4012 // I'll keep the new PID to avoid caching issues

// USB device descriptor
tusb_desc_device_t const desc_device =
    {
        .bLength = sizeof(tusb_desc_device_t),
        .bDescriptorType = TUSB_DESC_DEVICE,
        .bcdUSB = 0x0200,

        // Composite device, interfaces specify their class
        .bDeviceClass = 0x00,
        .bDeviceSubClass = 0x00,
        .bDeviceProtocol = 0x00,

        .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,

        .idVendor = USB_VID,
        .idProduct = USB_PID,
        .bcdDevice = 0x0100,

        .iManufacturer = 0x01,
        .iProduct = 0x02,
        .iSerialNumber = 0x03,

        .bNumConfigurations = 0x01};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&desc_device;
}

//--------------------------------------------------------------------//
// HID Report Descriptor
//--------------------------------------------------------------------//

uint8_t const desc_hid_report[] =
{
  TUD_HID_REPORT_DESC_GAMEPAD(HID_REPORT_ID(REPORT_ID_GAMEPAD1)),
  TUD_HID_REPORT_DESC_GAMEPAD_B(HID_REPORT_ID(REPORT_ID_GAMEPAD2))
};

// Invoked when received GET HID REPORT DESCRIPTOR
// Application return pointer to descriptor
// Descriptor contents must exist long enough for transfer to complete
uint8_t const * tud_hid_descriptor_report_cb(uint8_t instance)
{
  (void) instance;
  return desc_hid_report;
}

//--------------------------------------------------------------------//
// Configuration Descriptor
//--------------------------------------------------------------------//

enum
{
  ITF_NUM_HID,
  ITF_NUM_TOTAL
};

#define  CONFIG_TOTAL_LEN  (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN)

#define EPNUM_HID   0x81

uint8_t const desc_configuration[] =
{
  // Config number, interface count, string index, total length, attribute, power in mA
  TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),

  // Interface number, string index, protocol, report descriptor len, EP In address, size & polling interval
  TUD_HID_DESCRIPTOR(ITF_NUM_HID, 0, HID_ITF_PROTOCOL_NONE, sizeof(desc_hid_report), EPNUM_HID, CFG_TUD_HID_EP_BUFSIZE, 5)
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return desc_configuration;
}

//--------------------------------------------------------------------//
// String descriptors
//--------------------------------------------------------------------//

#define STRID_LANGID 0
#define STRID_MANUFACTURER 1
#define STRID_PRODUCT 2
#define STRID_SERIAL 3
#define STRID_GAMEPAD1 4
#define STRID_GAMEPAD2 5

// Supported strings
char const *string_desc[] =
    {
        (const char[]){0x09, 0x04}, // 0: LangID, no se usa directamente
        "Fede Corp",                // 1: Manufacturer
        "Dual Gamepad Pico",        // 2: Product
        "123456",                   // 3: Serial
        "Gamepad 1",                // 4: Interface 0
        "Gamepad 2",                // 5: Interface 1
};

static uint16_t _desc_str[32];

// Nueva firma de TinyUSB: devuelve uint16_t const*
uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;
    uint8_t chr_count;

    // Idioma (index 0)
    if (index == STRID_LANGID)
    {
        _desc_str[0] = (TUSB_DESC_STRING << 8) | (2 * 1 + 2);
        _desc_str[1] = 0x0409; // English (US)
        return _desc_str;
    }

    if (index >= sizeof(string_desc) / sizeof(string_desc[0]))
    {
        return NULL;
    }

    const char *str = string_desc[index];

    // ASCII -> UTF-16
    chr_count = (uint8_t)strlen(str);
    if (chr_count > 31)
        chr_count = 31;

    for (uint8_t i = 0; i < chr_count; i++)
    {
        _desc_str[1 + i] = (uint8_t)str[i];
    }

    _desc_str[0] = (TUSB_DESC_STRING << 8) | (2 * chr_count + 2);

    return _desc_str;
}

//--------------------------------------------------------------------//
// HID callbacks (stub)
//--------------------------------------------------------------------//

uint16_t tud_hid_get_report_cb(uint8_t instance,
                               uint8_t report_id,
                               hid_report_type_t report_type,
                               uint8_t *buffer,
                               uint16_t reqlen)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance,
                           uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const *buffer,
                           uint16_t bufsize)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)bufsize;
}
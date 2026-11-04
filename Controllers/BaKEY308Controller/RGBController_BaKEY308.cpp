/*---------------------------------------------------------*\
| RGBController_BaKEY308.cpp                                |
|                                                           |
|   RGBController for Ba-KEY308 keyboard                    |
|                                                           |
|   Junior Dorneles                             02 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstring>
#include "RGBController_BaKEY308.h"
#include "RGBControllerKeyNames.h"

#define NA 0xFFFFFFFF

static unsigned int matrix_map_bakey308[6][16] =
{
    /* Row 0 (13 keys): Esc, F1..F12, Knob NA */
    {   0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, NA, NA, NA },

    /* Row 1 (15 keys): ' ", 1..0, - _, = +, Backspace, PgUp */
    {  13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, NA, 27 },

    /* Row 2 (15 keys): Tab, Q..P, acute/grave, [ {, Enter, Delete */
    {  28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, NA, 42 },

    /* Row 3 (14 keys): CapsLk, A..L, Cedilla C, ~ ^, ] }, PgDn */
    {  43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, NA, NA, 56 },

    /* Row 4 (15 keys): Shift L, \ |, Z..M, , <, . >, ; :, / ?, Shift R, UP */
    {  57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, NA },

    /* Row 5 (10 keys): Ctrl L, Win, Alt L, Space, AltGr, Fn, Ctrl R, LEFT, DOWN, RIGHT */
    {  72, 73, 74, NA, NA, 75, NA, NA, NA, 76, 77, NA, 78, 79, 80, 81 }
};

struct BaKEY308Key
{
    const char*     name;
    unsigned char   row;
    unsigned char   col;
};

static const BaKEY308Key bakey308_led_mapping[82] =
{
    /* Row 0 (13 LEDs): Esc, F1..F12 */
    { KEY_EN_ESCAPE,            0,  0 },
    { KEY_EN_F1,                0,  1 },
    { KEY_EN_F2,                0,  2 },
    { KEY_EN_F3,                0,  3 },
    { KEY_EN_F4,                0,  4 },
    { KEY_EN_F5,                0,  5 },
    { KEY_EN_F6,                0,  6 },
    { KEY_EN_F7,                0,  7 },
    { KEY_EN_F8,                0,  8 },
    { KEY_EN_F9,                0,  9 },
    { KEY_EN_F10,               0, 10 },
    { KEY_EN_F11,               0, 11 },
    { KEY_EN_F12,               0, 12 },

    /* Row 1 (15 LEDs): ' ", 1..0, - _, = +, Backspace, PgUp */
    { KEY_EN_QUOTE,             1,  0 },
    { KEY_EN_1,                 1,  1 },
    { KEY_EN_2,                 1,  2 },
    { KEY_EN_3,                 1,  3 },
    { KEY_EN_4,                 1,  4 },
    { KEY_EN_5,                 1,  5 },
    { KEY_EN_6,                 1,  6 },
    { KEY_EN_7,                 1,  7 },
    { KEY_EN_8,                 1,  8 },
    { KEY_EN_9,                 1,  9 },
    { KEY_EN_0,                 1, 10 },
    { KEY_EN_MINUS,             1, 11 },
    { KEY_EN_EQUALS,            1, 12 },
    { KEY_EN_BACKSPACE,         1, 13 },
    { KEY_EN_PAGE_UP,           1, 14 },

    /* Row 2 (15 LEDs): Tab, Q..P, acute/grave, [ {, Enter, Delete */
    { KEY_EN_TAB,               2,  0 },
    { KEY_EN_Q,                 2,  1 },
    { KEY_EN_W,                 2,  2 },
    { KEY_EN_E,                 2,  3 },
    { KEY_EN_R,                 2,  4 },
    { KEY_EN_T,                 2,  5 },
    { KEY_EN_Y,                 2,  6 },
    { KEY_EN_U,                 2,  7 },
    { KEY_EN_I,                 2,  8 },
    { KEY_EN_O,                 2,  9 },
    { KEY_EN_P,                 2, 10 },
    { KEY_NORD_ACUTE_GRAVE,     2, 11 },
    { KEY_EN_LEFT_BRACKET,      2, 12 },
    { KEY_EN_ISO_ENTER,         2, 13 },
    { KEY_EN_DELETE,            2, 14 },

    /* Row 3 (14 LEDs): CapsLk, A..L, Cedilla C, ~ ^, ] }, PgDn */
    { KEY_EN_CAPS_LOCK,         3,  0 },
    { KEY_EN_A,                 3,  1 },
    { KEY_EN_S,                 3,  2 },
    { KEY_EN_D,                 3,  3 },
    { KEY_EN_F,                 3,  4 },
    { KEY_EN_G,                 3,  5 },
    { KEY_EN_H,                 3,  6 },
    { KEY_EN_J,                 3,  7 },
    { KEY_EN_K,                 3,  8 },
    { KEY_EN_L,                 3,  9 },
    { KEY_FR_CEDILLA_C,         3, 10 },
    { KEY_BR_TILDE,             3, 11 },
    { KEY_EN_RIGHT_BRACKET,     3, 13 },
    { KEY_EN_PAGE_DOWN,         3, 14 },

    /* Row 4 (15 LEDs): Shift L, \ |, Z..M, , <, . >, ; :, / ?, Shift R, UP */
    { KEY_EN_LEFT_SHIFT,        4,  0 },
    { KEY_EN_ISO_BACK_SLASH,    4,  1 },
    { KEY_EN_Z,                 4,  2 },
    { KEY_EN_X,                 4,  3 },
    { KEY_EN_C,                 4,  4 },
    { KEY_EN_V,                 4,  5 },
    { KEY_EN_B,                 4,  6 },
    { KEY_EN_N,                 4,  7 },
    { KEY_EN_M,                 4,  8 },
    { KEY_EN_COMMA,             4,  9 },
    { KEY_EN_PERIOD,            4, 10 },
    { KEY_EN_SEMICOLON,         4, 11 },
    { KEY_EN_FORWARD_SLASH,     4, 12 },
    { KEY_EN_RIGHT_SHIFT,       4, 13 },
    { KEY_EN_UP_ARROW,          4, 14 },

    /* Row 5 (10 LEDs): Ctrl L, Win, Alt L, Space, AltGr, Fn, Ctrl R, LEFT, DOWN, RIGHT */
    { KEY_EN_LEFT_CONTROL,      5,  0 },
    { KEY_EN_LEFT_WINDOWS,      5,  1 },
    { KEY_EN_LEFT_ALT,          5,  2 },
    { KEY_EN_SPACE,             5,  5 },
    { KEY_EN_RIGHT_ALT,         5,  9 },
    { KEY_EN_RIGHT_FUNCTION,    5, 10 },
    { KEY_EN_RIGHT_CONTROL,     5, 11 },
    { KEY_EN_LEFT_ARROW,        5, 12 },
    { KEY_EN_DOWN_ARROW,        5, 13 },
    { KEY_EN_RIGHT_ARROW,       5, 14 }
};

RGBController_BaKEY308::RGBController_BaKEY308(BaKEY308Controller* controller_ptr)
{
    controller          = controller_ptr;

    name                = controller->GetNameString();
    vendor              = "Ba-KEY308";
    type                = DEVICE_TYPE_KEYBOARD;
    description         = "Ba-KEY308 Keyboard";
    location            = controller->GetDeviceLocation();
    version             = controller->GetVersion();
    serial              = controller->GetSerialString();

    /*-----------------------------------------------------*\
    | Direct per-key RGB streaming mode                     |
    \*-----------------------------------------------------*/
    mode Direct;
    Direct.name         = "Direct";
    Direct.value        = 0xFFFF;
    Direct.flags        = MODE_FLAG_HAS_PER_LED_COLOR;
    Direct.color_mode   = MODE_COLORS_PER_LED;
    modes.push_back(Direct);

    SetupZones();
}

RGBController_BaKEY308::~RGBController_BaKEY308()
{
    Shutdown();
    delete controller;
}

void RGBController_BaKEY308::SetupZones()
{
    zone keyboard_zone;
    keyboard_zone.name          = ZONE_EN_KEYBOARD;
    keyboard_zone.type          = ZONE_TYPE_MATRIX;
    keyboard_zone.leds_min      = 82;
    keyboard_zone.leds_max      = 82;
    keyboard_zone.leds_count    = 82;
    keyboard_zone.matrix_map.Set(6, 16, (unsigned int *)matrix_map_bakey308);
    zones.push_back(keyboard_zone);

    for(unsigned int i = 0; i < 82; i++)
    {
        led key_led;
        key_led.name            = bakey308_led_mapping[i].name;
        key_led.value           = i;
        leds.push_back(key_led);
    }

    SetupColors();
}

void RGBController_BaKEY308::DeviceUpdateLEDs()
{
    unsigned char color_matrix[6 * 45];
    memset(color_matrix, 0x00, sizeof(color_matrix));

    for(std::size_t i = 0; i < leds.size() && i < 82; i++)
    {
        unsigned char r     = bakey308_led_mapping[i].row;
        unsigned char c     = bakey308_led_mapping[i].col;

        RGBColor color      = colors[i];
        unsigned int offset = (r * 15 + c) * 3;

        color_matrix[offset + 0] = RGBGetRValue(color);
        color_matrix[offset + 1] = RGBGetGValue(color);
        color_matrix[offset + 2] = RGBGetBValue(color);
    }

    controller->SendColors(color_matrix);
}

void RGBController_BaKEY308::DeviceUpdateZoneLEDs(int /*zone*/)
{
    DeviceUpdateLEDs();
}

void RGBController_BaKEY308::DeviceUpdateSingleLED(int /*led*/)
{
    DeviceUpdateLEDs();
}

void RGBController_BaKEY308::DeviceUpdateMode()
{
}

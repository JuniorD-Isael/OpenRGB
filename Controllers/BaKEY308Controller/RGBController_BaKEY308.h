/*---------------------------------------------------------*\
| RGBController_BaKEY308.h                                  |
|                                                           |
|   RGBController for Ba-KEY308 keyboard                    |
|                                                           |
|   Junior Dorneles                             02 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
#include "BaKEY308Controller.h"

class RGBController_BaKEY308 : public RGBController
{
public:
    RGBController_BaKEY308(BaKEY308Controller* controller_ptr);
    ~RGBController_BaKEY308();

    void SetupZones();

    void DeviceUpdateLEDs();
    void DeviceUpdateZoneLEDs(int zone);
    void DeviceUpdateSingleLED(int led);
    void DeviceUpdateMode();

private:
    BaKEY308Controller* controller;
};

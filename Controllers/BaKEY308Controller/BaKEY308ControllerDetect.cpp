/*---------------------------------------------------------*\
| BaKEY308ControllerDetect.cpp                              |
|                                                           |
|   Detector for Ba-KEY308 keyboard (Dongle 2.4G and Wired) |
|                                                           |
|   Junior Dorneles                             02 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <hidapi.h>
#include <cstring>
#include "DetectionManager.h"
#include "LogManager.h"
#include "BaKEY308Controller.h"
#include "RGBController_BaKEY308.h"

DetectedControllers DetectBaKEY308Controllers(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(!dev)
    {
        LOG_DEBUG("[Ba-KEY308] Failed to open HID path %s", info->path);
        return(detected_controllers);
    }

    /*-----------------------------------------------------*\
    | Branch by Product ID (Dongle vs Wired)                |
    \*-----------------------------------------------------*/
    if(info->product_id == BAKEY308_DONGLE_PID)
    {
        /*-------------------------------------------------*\
        | Dongle 2.4GHz: Query wireless status CMD 0xA0.    |
        | Local to dongle RAM, so no retry loop is needed.  |
        \*-------------------------------------------------*/
        unsigned char report[65];
        memset(report, 0x00, sizeof(report));

        report[0] = 0x00;
        report[1] = 0x00;
        report[2] = 0x06;
        report[3] = 0x00;
        report[4] = 0xA0;

        int res = hid_send_feature_report(dev, report, 65);
        if(res < 0)
        {
            LOG_DEBUG("[Ba-KEY308] Dongle feature report send failed on %s. Device rejected.", info->path);
            hid_close(dev);
            return(detected_controllers);
        }

        res = hid_get_feature_report(dev, report, 65);
        if(res < 11)
        {
            LOG_DEBUG("[Ba-KEY308] Dongle feature report read failed (len=%d < 11) on %s. Device rejected.", res, info->path);
            hid_close(dev);
            return(detected_controllers);
        }

        /*-------------------------------------------------*\
        | Validate dongle response:                         |
        | report[1] must be 0x02 (CMD_S_READY)              |
        | report[7] >= 1 (paired device present)            |
        | (report[9]<<8 | report[10]) == 0x0130 (PID)       |
        \*-------------------------------------------------*/
        unsigned short paired_pid = (report[9] << 8) | report[10];

        if((report[1] == 0x02) && (report[7] >= 1) && (paired_pid == BAKEY308_WIRED_PID))
        {
            LOG_DEBUG("[Ba-KEY308] Dongle raw response (11 bytes): %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                      report[0], report[1], report[2], report[3], report[4], report[5], report[6], report[7], report[8], report[9], report[10]);
            LOG_INFO("[Ba-KEY308] Wireless keyboard paired to dongle on %s (initial RF link: %s). Device accepted.",
                     info->path, (report[8] == 0x01) ? "ACTIVE" : "INACTIVE");
            BaKEY308Controller*     controller     = new BaKEY308Controller(dev, info->path, info->product_id, name);
            RGBController_BaKEY308* rgb_controller = new RGBController_BaKEY308(controller);
            detected_controllers.push_back(rgb_controller);
        }
        else
        {
            LOG_DEBUG("[Ba-KEY308] Dongle rejected on %s: resp[1]=0x%02X, resp[7]=0x%02X, resp[8]=0x%02X, pid=0x%04X (not paired to Ba-KEY308).",
                      info->path, report[1], report[7], report[8], paired_pid);
            hid_close(dev);
        }
    }
    else if(info->product_id == BAKEY308_WIRED_PID)
    {
        /*-------------------------------------------------*\
        | Wired USB: Query firmware version CMD 0x80.       |
        \*-------------------------------------------------*/
        unsigned char report[65];
        memset(report, 0x00, sizeof(report));

        report[0] = 0x00;
        report[1] = 0x00;
        report[2] = 0x02;
        report[3] = 0x00;
        report[4] = 0x80;

        int res = hid_send_feature_report(dev, report, 65);
        if(res < 0)
        {
            LOG_DEBUG("[Ba-KEY308] Wired feature report send failed on %s. Device rejected.", info->path);
            hid_close(dev);
            return(detected_controllers);
        }

        res = hid_get_feature_report(dev, report, 65);
        if(res < 11)
        {
            LOG_DEBUG("[Ba-KEY308] Wired feature report read failed (len=%d < 11) on %s. Device rejected.", res, info->path);
            hid_close(dev);
            return(detected_controllers);
        }

        /*-------------------------------------------------*\
        | Validate wired response:                          |
        | 1st signal: report[1] must be 0x02 (CMD_S_READY)  |
        | 2nd signal: report[9] != 0 (valid firmware patch) |
        \*-------------------------------------------------*/
        if((report[1] == 0x02) && (report[9] != 0))
        {
            LOG_DEBUG("[Ba-KEY308] Wired raw response (11 bytes): %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                      report[0], report[1], report[2], report[3], report[4], report[5], report[6], report[7], report[8], report[9], report[10]);
            LOG_INFO("[Ba-KEY308] Wired keyboard confirmed alive on %s (Firmware: %d.%d.%d). Device accepted.",
                     info->path, report[7], report[8], report[9]);
            BaKEY308Controller*     controller     = new BaKEY308Controller(dev, info->path, info->product_id, name);
            RGBController_BaKEY308* rgb_controller = new RGBController_BaKEY308(controller);
            detected_controllers.push_back(rgb_controller);
        }
        else
        {
            LOG_DEBUG("[Ba-KEY308] Wired keyboard rejected on %s: resp[1]=0x%02X, fw=%d.%d.%d (invalid response).",
                      info->path, report[1], report[7], report[8], report[9]);
            hid_close(dev);
        }
    }
    else
    {
        hid_close(dev);
    }

    return(detected_controllers);
}

REGISTER_HID_DETECTOR_I("Ba-KEY308 (Dongle)", DetectBaKEY308Controllers, BAKEY308_VID, BAKEY308_DONGLE_PID, 3);
REGISTER_HID_DETECTOR_I("Ba-KEY308 (Wired)",  DetectBaKEY308Controllers, BAKEY308_VID, BAKEY308_WIRED_PID,  3);

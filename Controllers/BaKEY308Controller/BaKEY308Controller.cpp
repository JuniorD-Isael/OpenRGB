/*---------------------------------------------------------*\
| BaKEY308Controller.cpp                                    |
|                                                           |
|   Driver for Ba-KEY308 keyboard                           |
|                                                           |
|   Junior Dorneles                             02 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstring>
#include "BaKEY308Controller.h"
#include "LogManager.h"
#include "StringUtils.h"

BaKEY308Controller::BaKEY308Controller(hid_device* dev_handle, const char* path, unsigned short pid, std::string dev_name)
{
    dev                 = dev_handle;
    location            = path;
    name                = dev_name;
    usb_pid             = pid;
    last_frame_time     = std::chrono::steady_clock::now();
    probe_thread        = nullptr;
    thread_running      = false;
    link_state          = (usb_pid == BAKEY308_WIRED_PID) ? 1 : -1;
    restoring_burst     = false;
    has_frame_applied   = false;

    memset(last_color_matrix, 0x00, sizeof(last_color_matrix));

    if(usb_pid == BAKEY308_WIRED_PID)
    {
        version = "Wired (USB)";
    }
    else
    {
        version = "Wireless (2.4GHz)";

        /*-------------------------------------------------*\
        | Start background RF link probe thread on 2.4GHz   |
        \*-------------------------------------------------*/
        thread_running = true;
        probe_thread   = new std::thread(&BaKEY308Controller::ProbeThreadFunction, this);
    }
}

BaKEY308Controller::~BaKEY308Controller()
{
    /*-----------------------------------------------------*\
    | Stop and join the probe thread before closing dev     |
    \*-----------------------------------------------------*/
    if(probe_thread)
    {
        thread_running = false;
        if(probe_thread->joinable())
        {
            probe_thread->join();
        }
        delete probe_thread;
        probe_thread = nullptr;
    }

    std::lock_guard<std::mutex> lock(hid_mutex);
    if(dev)
    {
        hid_close(dev);
        dev = nullptr;
    }
}

std::string BaKEY308Controller::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string BaKEY308Controller::GetNameString()
{
    return(name);
}

std::string BaKEY308Controller::GetSerialString()
{
    std::lock_guard<std::mutex> lock(hid_mutex);
    if(!dev)
    {
        return("");
    }

    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev, serial_string, 128);

    if(ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

std::string BaKEY308Controller::GetVersion()
{
    return(version);
}

unsigned short BaKEY308Controller::GetUSBPID()
{
    return(usb_pid);
}

void BaKEY308Controller::SendFrameInternal(const unsigned char* color_matrix)
{
    if(!dev)
    {
        return;
    }

    unsigned char target_dev = (usb_pid == BAKEY308_WIRED_PID) ? 0x00 : 0x10;

    for(unsigned char r = 0; r < 6; r++)
    {
        unsigned char report[65];
        memset(report, 0x00, sizeof(report));

        /*-------------------------------------------------*\
        | Class 0x03 (Lighting), CMD 0x04 (StreamFrame).    |
        | Byte 8 is 0x01 for rows 0..4 (buffer accumulation)|
        | and 0x81 on row 5 to latch the complete frame     |
        | into the active PWM display buffer.               |
        \*-------------------------------------------------*/
        report[0]   = 0x00;
        report[1]   = target_dev;
        report[2]   = 51;
        report[3]   = 0x03;
        report[4]   = 0x04;
        report[5]   = 0x01;
        report[6]   = 0x00;
        report[7]   = 0x01;
        report[8]   = (r == 5) ? 0x81 : 0x01;
        report[9]   = r;
        report[10]  = 0x00;
        report[11]  = 14;

        memcpy(&report[12], &color_matrix[r * 45], 45);

        int res = hid_send_feature_report(dev, report, 65);
        if(res < 0)
        {
            LOG_DEBUG("[Ba-KEY308] SendFrameInternal: failed to send row %d (res=%d)", r, res);
            return;
        }

        /*-------------------------------------------------*\
        | Short inter-row delay to guarantee packet ordering|
        \*-------------------------------------------------*/
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    last_frame_time = std::chrono::steady_clock::now();
}

void BaKEY308Controller::SendColors(const unsigned char* color_matrix)
{
    std::lock_guard<std::mutex> lock(hid_mutex);

    /*-----------------------------------------------------*\
    | Always cache the latest color frame                   |
    \*-----------------------------------------------------*/
    memcpy(last_color_matrix, color_matrix, sizeof(last_color_matrix));
    has_frame_applied = true;

    if(!dev)
    {
        return;
    }

    /*-----------------------------------------------------*\
    | If the RF link is inactive (0) or we are currently in |
    | the post-wake boot restoration window, only cache the |
    | frame to prevent flooding a dead or busy RF link.     |
    \*-----------------------------------------------------*/
    if((link_state == 0) || restoring_burst)
    {
        return;
    }

    /*-----------------------------------------------------*\
    | Frame-rate throttle on 2.4GHz dongle to prevent RF    |
    | congestion (max ~33 FPS = 30ms interval between frames|
    \*-----------------------------------------------------*/
    if(usb_pid == BAKEY308_DONGLE_PID)
    {
        auto now     = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_frame_time).count();

        if(elapsed < 30)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(30 - elapsed));
        }
    }

    SendFrameInternal(color_matrix);
}

void BaKEY308Controller::ProbeThreadFunction()
{
    int current_link = -1;

    while(thread_running)
    {
        int new_link = -1;

        /*-------------------------------------------------*\
        | Query dongle RF link state via CMD 0xA0           |
        \*-------------------------------------------------*/
        {
            std::lock_guard<std::mutex> lock(hid_mutex);
            if(!dev)
            {
                break;
            }

            unsigned char req[65];
            memset(req, 0x00, sizeof(req));
            req[0] = 0x00;
            req[2] = 0x06;
            req[4] = 0xA0;

            unsigned char resp[65];
            memset(resp, 0x00, sizeof(resp));

            int send_res = hid_send_feature_report(dev, req, sizeof(req));
            int get_res  = hid_get_feature_report(dev, resp, sizeof(resp));

            if((send_res >= 0) && (get_res >= 11))
            {
                new_link = (resp[8] == 0x01) ? 1 : 0;
            }
        }

        /*-------------------------------------------------*\
        | Handle initial link state                         |
        \*-------------------------------------------------*/
        if((current_link == -1) && (new_link != -1))
        {
            current_link = new_link;
            link_state   = new_link;
            LOG_INFO("[Ba-KEY308] Initial RF link state: %s", (new_link == 1) ? "ACTIVE" : "INACTIVE");
        }
        /*-------------------------------------------------*\
        | Handle transition 1 -> 0 (Sleep / Switched OFF)   |
        \*-------------------------------------------------*/
        else if((current_link == 1) && (new_link == 0))
        {
            current_link = 0;
            link_state   = 0;
            LOG_INFO("[Ba-KEY308] RF link state changed: ACTIVE -> INACTIVE (sleep/off)");
        }
        /*-------------------------------------------------*\
        | Handle transition 0 -> 1 (Wake / Switched ON)     |
        \*-------------------------------------------------*/
        else if((current_link == 0) && (new_link == 1))
        {
            current_link = 1;
            link_state   = 1;
            LOG_INFO("[Ba-KEY308] RF link state changed: INACTIVE -> ACTIVE (waking up)");

            /*---------------------------------------------*\
            | Post-wake restoration burst:                 |
            | Re-send last cached color frame every 500ms   |
            | for 6 seconds (12 cycles) to reliably lock    |
            | after the keyboard hardware boot animation.   |
            \*---------------------------------------------*/
            restoring_burst = true;

            for(int cycle = 0; (cycle < 12) && thread_running; cycle++)
            {
                {
                    std::lock_guard<std::mutex> lock(hid_mutex);
                    if(has_frame_applied && dev)
                    {
                        SendFrameInternal(last_color_matrix);
                    }
                }

                /*-----------------------------------------*\
                | Sleep 500ms in 100ms slices checking      |
                | thread_running for responsive shutdown    |
                \*-----------------------------------------*/
                for(int slice = 0; (slice < 5) && thread_running; slice++)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
            }

            restoring_burst = false;
            LOG_INFO("[Ba-KEY308] RF wake restoration burst completed");
        }

        /*-------------------------------------------------*\
        | Normal polling interval: ~250ms (in 50ms slices)  |
        \*-------------------------------------------------*/
        for(int slice = 0; (slice < 5) && thread_running; slice++)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
}

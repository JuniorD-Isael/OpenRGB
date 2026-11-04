/*---------------------------------------------------------*\
| BaKEY308Controller.h                                      |
|                                                           |
|   Driver for Ba-KEY308 keyboard                           |
|                                                           |
|   Junior Dorneles                             02 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include <hidapi.h>

#define BAKEY308_VID            0x260D
#define BAKEY308_WIRED_PID      0x0130
#define BAKEY308_DONGLE_PID     0x0042

class BaKEY308Controller
{
public:
    BaKEY308Controller(hid_device* dev_handle, const char* path, unsigned short pid, std::string dev_name);
    ~BaKEY308Controller();

    std::string     GetDeviceLocation();
    std::string     GetNameString();
    std::string     GetSerialString();
    std::string     GetVersion();
    unsigned short  GetUSBPID();

    void            SendColors(const unsigned char* color_matrix);

private:
    hid_device*                             dev;
    std::string                             location;
    std::string                             name;
    std::string                             version;
    unsigned short                          usb_pid;
    std::chrono::steady_clock::time_point   last_frame_time;

    std::mutex                              hid_mutex;
    std::thread*                            probe_thread;
    std::atomic<bool>                       thread_running;
    std::atomic<int>                        link_state;
    std::atomic<bool>                       restoring_burst;
    std::atomic<bool>                       has_frame_applied;
    unsigned char                           last_color_matrix[6 * 45];

    void                                    ProbeThreadFunction();
    void                                    SendFrameInternal(const unsigned char* color_matrix);
};

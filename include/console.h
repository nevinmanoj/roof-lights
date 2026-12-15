#pragma once

// =====================================================
//  Serial console (115200). Type a name + Enter to send
//  it: any code in codes.h, or ac_temp_up, ac_temp_down,
//  fan_on, fan_off. Commands:
//    list     names you can send
//    status   AC, fan, Wi-Fi and relay state
//  AC and fan codes (ac_on, fan_speed_3, ...) go through
//  the same relay power sequence as Alexa.
//    scan     visible 2.4 GHz networks
//    restart  reboot (leaves Wi-Fi cleanly)
// =====================================================

// Reads serial input; call once per loop().
void consolePoll();

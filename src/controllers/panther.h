#pragma once

#include "../controller.h"

// private identity data, included only by controller.c
static const ControllerPersonality pantherDcPersonality = {
    .info = {.Func = FUNC_CONTROLLER,
             .FuncData = {0x003fffffu, 0u, 0u}, // pantherDcPersonality always advertises all buttons and six axes
             .AreaCode = 0xffu,
             .ConnectorDirection = 0u,
             .ProductName = "Dreamcast PantherDC Controller",
             .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
             .StandbyPower = 430u,
             .MaxPower = 500u},

    .allInfo = {
        .Device = {.Func = FUNC_CONTROLLER,
                   .FuncData = {0x003fffffu, 0u, 0u}, // pantherDcPersonality always advertises all buttons and six axes
                   .AreaCode = 0xffu,
                   .ConnectorDirection = 0u,
                   .ProductName = "Dreamcast PantherDC Controller",
                   .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
                   .StandbyPower = 430u,
                   .MaxPower = 500u},
        .FreeDeviceStatus =
            "Version 1.010,1998/09/28,315-6211-AB   ,Analog Module : The 4th Edition.5/8  +DF"},

    .secondStickAxes = 0u};

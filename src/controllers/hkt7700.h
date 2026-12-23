#pragma once

#include "../controller.h"

// private identity data, included only by controller.c
static const ControllerPersonality hkt7700Personality = {
    .info = {.Func = FUNC_CONTROLLER,
             .FuncData = {0x000f06feu, 0u, 0u},
             .AreaCode = 0xffu,
             .ConnectorDirection = 0u,
             .ProductName = "Dreamcast Controller          ",
             .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
             .StandbyPower = 430u,
             .MaxPower = 500u},

    // preserve the different padding in the original AllDeviceInfo strings
    .allInfo = {
        .Device = {.Func = FUNC_CONTROLLER,
                   .FuncData = {0x000f06feu, 0u, 0u},
                   .AreaCode = 0xffu,
                   .ConnectorDirection = 0u,
                   .ProductName = "Dreamcast Controller         ",
                   .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.    ",
                   .StandbyPower = 430u,
                   .MaxPower = 500u},
        .FreeDeviceStatus =
            "Version 1.010,1998/09/28,315-6211-AB   ,Analog Module : The 4th Edition.5/8  +DF"},

    .secondStickAxes = 0x00300000u // optional FT0 read blocks 20/21 for analog axes 5/6
};

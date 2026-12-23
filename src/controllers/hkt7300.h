#pragma once

#include "../controller.h"

// private identity data, included only by controller.c
static const ControllerPersonality hkt7300Personality = {
    .info = {.Func = FUNC_CONTROLLER,
             .FuncData = {0x000007ffu, 0u, 0u},
             .AreaCode = 0xffu,
             .ConnectorDirection = 0u,
             .ProductName = "Arcade Stick                  ",
             .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
             .StandbyPower = 170u,
             .MaxPower = 300u},

    .allInfo = {
        .Device = {.Func = FUNC_CONTROLLER,
                   .FuncData = {0x000007ffu, 0u, 0u},
                   .AreaCode = 0xffu,
                   .ConnectorDirection = 0u,
                   .ProductName = "Arcade Stick                  ",
                   .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
                   .StandbyPower = 170u,
                   .MaxPower = 300u},
        .FreeDeviceStatus =
            "Version 1.000,1998/06/09,315-6125-AC   ,Direction Key & A,B,C,X,Y,Z,Start Button"},

    .secondStickAxes = 0u};

#pragma once

#include "../controller.h"

// Sega L1_pmc090e, sections 3 and 5; no analog axes or expansion connectors
static const ControllerPersonality popnMusicPersonality = {
    .info = {.Func = FUNC_CONTROLLER,
             .FuncData = {0x000006ffu, 0u, 0u},
             .AreaCode = 0xffu,
             .ConnectorDirection = 0u,
             .ProductName = "pop'n music controller        ",
             .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD      ",
             .StandbyPower = 170u,
             .MaxPower = 300u},

    .allInfo = {
        .Device = {.Func = FUNC_CONTROLLER,
                   .FuncData = {0x000006ffu, 0u, 0u},
                   .AreaCode = 0xffu,
                   .ConnectorDirection = 0u,
                   .ProductName = "pop'n music controller        ",
                   .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD      ",
                   .StandbyPower = 170u,
                   .MaxPower = 300u},
        .FreeDeviceStatus =
            "Version 1.000,1998/10/29,315-6125-AK ,Da,Ua,Ra,La,A,B,C,X,Y,Start Button"},

    .secondStickAxes = 0u};

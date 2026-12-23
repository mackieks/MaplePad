#pragma once

#include "../controller.h"

// shipping identity from gc339's Twin-Stick capture, not the preliminary Sega bitmask
// https://www.gamoover.net/Forums/index.php?topic=21932.msg326227#msg326227
// FreeDeviceStatus comes from Sega's HKT-7500 section 5.3
static const ControllerPersonality hkt7500Personality = {
    .info = {.Func = FUNC_CONTROLLER,
             .FuncData = {0x0000fefeu, 0u, 0u},
             .AreaCode = 0xffu,
             .ConnectorDirection = 0u,
             .ProductName = "Twin-Stick                    ",
             .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
             .StandbyPower = 220u,
             .MaxPower = 300u},

    .allInfo = {
        .Device = {.Func = FUNC_CONTROLLER,
                   .FuncData = {0x0000fefeu, 0u, 0u},
                   .AreaCode = 0xffu,
                   .ConnectorDirection = 0u,
                   .ProductName = "Twin-Stick                    ",
                   .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
                   .StandbyPower = 220u,
                   .MaxPower = 300u},
        .FreeDeviceStatus =
            "Version 1.000,1999/05/21,315-6211-AF   ,Ra,La,Da,Ua,Rb,Lb,Db,Ub,A,B,X,Y,D,S key"},

    .secondStickAxes = 0u};

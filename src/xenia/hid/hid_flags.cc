/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#include "xenia/hid/hid_flags.h"

DEFINE_bool(guide_button, false, "Forward guide button presses to guest.",
            "HID");
DEFINE_bool(dsu_enabled, false, "Enable Cemuhook DSU UDP virtual controller.",
            "DSU");
DEFINE_string(dsu_host, "192.168.0.150", "DSU server IPv4 host.", "DSU");
DEFINE_int32(dsu_port, 26760, "DSU server UDP port.", "DSU");
DEFINE_int32(dsu_local_player, 0, "Local XInput user index for DSU (0-3).",
             "DSU");
DEFINE_int32(dsu_slot, 0, "DSU controller slot (0-3).", "DSU");

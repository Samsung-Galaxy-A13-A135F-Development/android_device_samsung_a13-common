/*
 * SPDX-FileCopyrightText: 2021-2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Board specific nodes
 *
 * If your kernel exposes these controls in another place, you can either
 * symlink to the locations given here, or override this header in your
 * device tree.
 */

// Touchscreen suspend/resume: "<display_state>,<display_event>".
// display_state: 1 = OFF, 2 = ON; display_event: 0 = EARLY, 1 = LATE.
// See drivers/input/sec_input/sec_input.h, enum display_state / display_event.
#define TSP_ENABLED_NODE "/sys/class/sec/tsp/enabled"

// Panel brightness. 0 means the panel is off, 1..max means the screen is on.
// Android's minimum brightness is 1, so 0 always means "screen off".
#define PANEL_BRIGHTNESS_NODE "/sys/class/backlight/panel/brightness"

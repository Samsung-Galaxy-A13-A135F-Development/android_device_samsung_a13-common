/*
 * SPDX-FileCopyrightText: 2025-2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.samsung.touch.sysinput-service"

#include <log/log.h>

#include <fstream>
#include <string>
#include <thread>

#include "samsung_touch.h"

namespace {

using namespace std::chrono_literals;

constexpr auto kPollInterval = 200ms;
// Give the panel time to come up, the in-cell touch is powered by it.
constexpr auto kPanelSettle = 300ms;
constexpr auto kStepDelay = 100ms;

// The Novatek NT36xxx driver does not listen to panel events: nvt_ts_suspend
// and nvt_ts_resume are only called through the enabled node. The controller
// firmware lives in RAM and is lost when the panel is powered off;
// nvt_ts_resume loads it again. Without this service touch dies after the
// first screen off.
constexpr const char* kDisplayOffEarly = "1,0";
constexpr const char* kDisplayOnEarly = "2,0";
constexpr const char* kDisplayOnLate = "2,1";

bool WriteEnabled(const char* value) {
    std::ofstream node(TSP_ENABLED_NODE);
    if (!node.is_open()) {
        ALOGE("cannot open %s", TSP_ENABLED_NODE);
        return false;
    }
    node << value;
    node.close();
    if (node.fail()) {
        ALOGE("cannot write \"%s\" to %s", value, TSP_ENABLED_NODE);
        return false;
    }
    return true;
}

// Returns -1 if the node cannot be read.
int ReadBrightness() {
    std::ifstream node(PANEL_BRIGHTNESS_NODE);
    if (!node.is_open()) {
        return -1;
    }
    int value = -1;
    node >> value;
    return node.fail() ? -1 : value;
}

void OnScreenOff() {
    ALOGI("screen off, suspending touchscreen");
    WriteEnabled(kDisplayOffEarly);
}

void OnScreenOn() {
    std::this_thread::sleep_for(kPanelSettle);
    ALOGI("screen on, resuming touchscreen");
    // The order matters. "2,1" alone is not enough: nvt_ts_resume returns
    // early if it thinks the power is still on, so report screen off first.
    WriteEnabled(kDisplayOffEarly);
    std::this_thread::sleep_for(kStepDelay);
    WriteEnabled(kDisplayOnEarly);
    std::this_thread::sleep_for(kStepDelay);
    WriteEnabled(kDisplayOnLate);
}

}  // namespace

int main() {
    int previous = -1;

    while (true) {
        int brightness = ReadBrightness();

        if (brightness < 0) {
            // Driver not ready yet or node gone: wait, keep the state.
            std::this_thread::sleep_for(kPollInterval);
            continue;
        }

        if (previous < 0) {
            // First read. At boot the firmware is already loaded,
            // just remember the state.
            ALOGI("started, brightness %d", brightness);
        } else if (brightness == 0 && previous != 0) {
            OnScreenOff();
        } else if (brightness != 0 && previous == 0) {
            OnScreenOn();
        }

        previous = brightness;
        std::this_thread::sleep_for(kPollInterval);
    }
}

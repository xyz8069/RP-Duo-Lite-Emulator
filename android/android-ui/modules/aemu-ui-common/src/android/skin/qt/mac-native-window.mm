/* Copyright (C) 2015 The Android Open Source Project
 **
 ** This software is licensed under the terms of the GNU General Public
 ** License version 2, as published by the Free Software Foundation, and
 ** may be copied, distributed, and modified under those terms.
 **
 ** This program is distributed in the hope that it will be useful,
 ** but WITHOUT ANY WARRANTY; without even the implied warranty of
 ** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 ** GNU General Public License for more details.
 */

#include <Carbon/Carbon.h>
#include <Cocoa/Cocoa.h>
#include <IOKit/hid/IOHIDManager.h>
#include <IOKit/hid/IOHIDUsageTables.h>

#include "android/utils/system.h"

#import "android/skin/qt/mac-native-window.h"

void* getNSWindow(void* ns_view) {
    NSView *view = (NSView *)ns_view;
    if (!view) {
        return NULL;
    }
    Class viewClass = [view class];
    Class nsviewClass = [NSView class];
    if ([viewClass isSubclassOfClass:nsviewClass ]) {
        return [view window];
    } else {
        return view;
    }

}

void nsWindowHideWindowButtons(void* ns_window) {
    NSWindow *window = (NSWindow *)ns_window;
    if (!window) {
        return;
    }
    [[window standardWindowButton:NSWindowCloseButton] setHidden:true];
    [[window standardWindowButton:NSWindowMiniaturizeButton] setHidden:true];
    [[window standardWindowButton:NSWindowZoomButton] setHidden:true];
    [window setCollectionBehavior:NSWindowCollectionBehaviorFullScreenAuxiliary];
}

int numHeldMouseButtons() {
    return (int) [NSEvent pressedMouseButtons];
}

void nsWindowAdopt(void *ns_parent, void *ns_child) {
    NSWindow *parent = (NSWindow*)ns_parent, *child = (NSWindow*)ns_child;
    [parent addChildWindow:child ordered:NSWindowAbove];
}

bool isOptionKeyHeld() {
    return (NSEventModifierFlagOption & [NSEvent modifierFlags]) != 0;
}

static IOHIDManagerRef rpHidManager;
static void (*rpHidSend)(int, int, int);
static int rpHat = -1;

static void rpHidValue(void*, IOReturn, void*, IOHIDValueRef value) {
    if (!rpHidSend) return;
    IOHIDElementRef element = IOHIDValueGetElement(value);
    uint32_t page = IOHIDElementGetUsagePage(element);
    uint32_t usage = IOHIDElementGetUsage(element);
    CFIndex raw = IOHIDValueGetIntegerValue(value);
    if (page == kHIDPage_Button && usage >= 1 && usage <= 13) {
        static const int buttons[] = {
            0x130, 0x131, 0x133, 0x134, 0x136, 0x137, 0x138,
            0x139, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e
        };
        rpHidSend(1, buttons[usage - 1], raw != 0);
        return;
    }
    if (page != kHIDPage_GenericDesktop) return;
    if (usage == kHIDUsage_GD_Hatswitch) {
        int hat = (raw >= 0 && raw <= 7) ? (int)raw : -1;
        if (hat == rpHat) return;
        rpHat = hat;
        rpHidSend(1, 0x220, hat == 7 || hat == 0 || hat == 1);
        rpHidSend(1, 0x221, hat >= 3 && hat <= 5);
        rpHidSend(1, 0x222, hat >= 5 && hat <= 7);
        rpHidSend(1, 0x223, hat >= 1 && hat <= 3);
        return;
    }
    int axis = -1;
    switch (usage) {
        case kHIDUsage_GD_X: axis = 0; break;
        case kHIDUsage_GD_Y: axis = 1; break;
        case kHIDUsage_GD_Rx: axis = 3; break;
        case kHIDUsage_GD_Ry: axis = 4; break;
        case kHIDUsage_GD_Z: axis = 2; break;
        case kHIDUsage_GD_Rz: axis = 5; break;
        default: return;
    }
    CFIndex min = IOHIDElementGetLogicalMin(element);
    CFIndex max = IOHIDElementGetLogicalMax(element);
    if (max <= min) return;
    double normalized = (double)(raw - min) / (double)(max - min);
    normalized = fmax(0.0, fmin(1.0, normalized));
    int output = (axis == 2 || axis == 5)
            ? (int)lround(normalized * 255.0)
            : (int)lround((normalized * 2.0 - 1.0) * 32767.0);
    if (axis != 2 && axis != 5 && abs(output) < 2500) output = 0;
    rpHidSend(3, axis, output);
}

static void rpHidRemoved(void*, IOReturn, void*, IOHIDDeviceRef) {
    if (!rpHidSend) return;
    const int buttons[] = {0x130,0x131,0x133,0x134,0x136,0x137,0x138,
                           0x139,0x13a,0x13b,0x13c,0x13d,0x13e,
                           0x220,0x221,0x222,0x223};
    for (int button : buttons) rpHidSend(1, button, 0);
    for (int axis = 0; axis <= 5; ++axis) rpHidSend(3, axis, 0);
    rpHat = -1;
}

void rpMacStartGamepads(void (*send)(int, int, int)) {
    if (rpHidManager) return;
    rpHidSend = send;
    rpHidManager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (!rpHidManager) return;
    NSDictionary* gamepad = @{
        @kIOHIDDeviceUsagePageKey: @(kHIDPage_GenericDesktop),
        @kIOHIDDeviceUsageKey: @(kHIDUsage_GD_GamePad)
    };
    NSDictionary* joystick = @{
        @kIOHIDDeviceUsagePageKey: @(kHIDPage_GenericDesktop),
        @kIOHIDDeviceUsageKey: @(kHIDUsage_GD_Joystick)
    };
    IOHIDManagerSetDeviceMatchingMultiple(rpHidManager,
            (__bridge CFArrayRef)@[gamepad, joystick]);
    IOHIDManagerRegisterInputValueCallback(rpHidManager, rpHidValue, nullptr);
    IOHIDManagerRegisterDeviceRemovalCallback(rpHidManager, rpHidRemoved, nullptr);
    IOHIDManagerScheduleWithRunLoop(rpHidManager, CFRunLoopGetMain(), kCFRunLoopDefaultMode);
    IOHIDManagerOpen(rpHidManager, kIOHIDOptionsTypeNone);
}

const char* keyboard_host_layout_name_macImpl() {
    TISInputSourceRef inputSource = TISCopyCurrentKeyboardLayoutInputSource();
    NSString* inputSourceID = (NSString*)TISGetInputSourceProperty(
            inputSource, kTISPropertyInputSourceID);
    return [inputSourceID UTF8String];
}

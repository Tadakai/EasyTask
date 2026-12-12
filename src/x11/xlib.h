#pragma once

// Include this after every Qt header: Xlib defines macros with common names.
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xproto.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>
#include <X11/extensions/record.h>

namespace easytask::xcode {
constexpr int keyPress = KeyPress;
constexpr int keyRelease = KeyRelease;
constexpr int buttonPress = ButtonPress;
constexpr int buttonRelease = ButtonRelease;
constexpr int motion = MotionNotify;
} // namespace easytask::xcode

#undef KeyPress
#undef KeyRelease
#undef ButtonPress
#undef ButtonRelease
#undef None
#undef Bool

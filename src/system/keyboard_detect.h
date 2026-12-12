#pragma once

#include "system/keyboard_parsers.h"

namespace easytask {

struct DetectedLayout {
    KeyboardLayout keyboard;
    QString source; ///< Which method answered, for diagnostics.
};

/// Asks the compositor first, then generic sources, and finally assumes "us".
DetectedLayout detectKeyboardLayout();

} // namespace easytask

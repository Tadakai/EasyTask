# EasyTask

EasyTask records and replays mouse and keyboard macros inside an isolated screen. The macro has its
own pointer and keyboard, so you can keep using your computer while it runs.

## Features

- Record your actions, or build them by hand: clicks, auto clicks, waits and key presses
- Repeat a set number of times or until stopped
- Configurable hotkeys, plus recording and running clocks
- Keyboard layout detection on Hyprland, Sway, niri, GNOME and KDE, with generic fallbacks
- Dark interface

## Requirements

- Linux with an X11 or XWayland display
- C++20 compiler and CMake 3.22 or newer
- Qt 6.4 or newer, libX11 1.7 or newer, libXtst
- Xephyr, and `setxkbmap` to apply the keyboard layout

## Installation

Arch Linux and derivatives:

```sh
sudo pacman -S --needed gcc cmake qt6-base libx11 libxtst xorg-server-xephyr xorg-setxkbmap xorg-xwayland
```

Ubuntu 24.04:

```sh
sudo apt install g++ cmake qt6-base-dev libx11-dev libxtst-dev xserver-xephyr x11-xkb-utils xwayland
```

Then, inside the project directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/easytask
```

`./build/easytask --check` shows what was detected on your system.

## Usage

1. Close the program you want to automate, choose it and press **Open program**.
2. Move the isolated screen to another monitor. On tiling compositors, make it floating.
3. Press F9, perform the actions on the isolated screen, and press F9 again.
4. Choose the number of repetitions and press F10. Press F10 again to stop.

## How it works

- **Isolation:** EasyTask starts Xephyr, a nested X server shown as a window. The chosen program is
  launched with `DISPLAY` pointing to it and without access to the Wayland session, so it has a
  separate pointer, keyboard and focus.
- **Recording:** the XRecord extension reports every input event of the nested server, and each one
  is stored with its time offset.
- **Playback:** a background thread injects the events with the XTest extension on its own
  connection. Deadlines are absolute, so delays do not accumulate, and held keys and buttons are
  released when a run stops.
- **Hotkeys and picking:** the hotkeys are grabbed on the nested server, and picking a position
  grabs its pointer, so neither reaches the program.
- **Keyboard:** the active layout is read from the compositor and applied with `setxkbmap`.
- **Storage:** macros are versioned JSON files. The last session is kept in
  `~/.config/EasyTask/session.json`.

The code is C++20 with Qt 6 Widgets, Xlib and Xtst.

## Limitations

- Programs that only support Wayland cannot run on the isolated screen.
- Demanding 3D games may run slowly or not start.
- Hotkeys work while the EasyTask window or the isolated screen has focus.

## License

Released under the MIT License. See [LICENSE](LICENSE).

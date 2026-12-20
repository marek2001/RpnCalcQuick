# RpnCalcQuick - RPN Calculator

[![Version](https://img.shields.io/badge/version-1.0-blue.svg)](https://github.com/marek2001/RpnCalcQuick)
[![Release Pipeline](https://github.com/marek2001/RpnCalcQuick/actions/workflows/cmake-multi-platform.yml/badge.svg)](https://github.com/marek2001/RpnCalcQuick/actions/workflows/cmake-multi-platform.yml)
[![Latest Release](https://img.shields.io/github/v/release/marek2001/RpnCalcQuick)](https://github.com/marek2001/RpnCalcQuick/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

RpnCalcQuick is a modern Reverse Polish Notation (RPN) calculator built with **C++20** and **Qt 6**. It features a robust Model-View-ViewModel (MVVM) architecture, combining high-performance C++ core logic with a responsive Qt Quick (QML) interface.

Designed to be lightweight and keyboard-friendly, it fits perfectly on your desktop alongside other windows.

![RpnCalcQuick screenshot](images/screenshot.png) ![RpnCalcQuick screenshot](images/screenshot2.png)

## Features

### Core Functionality
* **RPN Logic:** Classic stack-based calculation method (no parentheses needed).
* **Dynamic Stack:** View calculations in real-time. Supports scrolling, moving items, removing entries, **swap** (`x↔y`), **roll** (`roll↓`/`roll↑`), and **LASTx** (with live value preview in tooltip).
* **Stack Aggregations & Memory:** One-click `Σ` (sum) and `avg` buttons on the toolbar (plus `min`/`max` under the `Stack` menu), physics constants (`c`, `h`, `G`, `Nₐ`, `kB`, `g`), and persistent memory registers (`M0`–`M9` with `STO`/`RCL`/`CLR`).
* **Programmer Base Modes:** Switch between **DEC / HEX / BIN / OCT** directly from the mode bar (supports `0x`/`0b`/`0o` prefixes and shows an `A–F` row in `HEX` mode).
* **Undo / Redo:** Full undo/redo support across operations, constants, in-place stack edits, moves, and removals.
* **Precision Control:**
    * **Scientific:** Standard scientific notation (e.g., `1.23 * 10^5`; omits `* 10^0` when exponent is `0`).
    * **Engineering:** Exponents are multiples of 3.
    * **Simple:** Standard decimal notation with grouping.
    * Configurable precision limit (protected globally to 15 digits to ensure accuracy).

### User Interface & Desktop Integration
* **Structured History Log:** Scrollable list of recent operations (up to 200 entries) with error highlighting and **double-click to push a result back** onto the stack.
* **Clipboard Support:** Copy the selected (or top) stack item with `Ctrl+C` and paste numbers directly with `Ctrl+V`.
* **Theme & Window Options:** Switch between **System / Light / Dark** themes and toggle **Always on Top** via the `View` menu.
* **In-App Shortcuts Guide:** Open `Help → Keyboard Shortcuts` for a quick reference cheat-sheet.
* **Session Persistence:** Automatically restores your stack, memory registers, history, `LASTx`, notation, precision, theme, window size/position, and split ratio.

### Advanced Interaction
* **Stack Manipulation:**
    * **In-Place Editing:** Double-click any item on the stack to edit its value directly.
    * **Keyboard Reordering:** Move items up/down the stack using `Shift+Up` / `Shift+Down`.
* **Smart Input:** Intelligent keypad that adapts to window size.

## Keyboard Shortcuts

RpnCalcQuick is designed to be used without a mouse.

| Key | Action |
| :--- | :--- |
| **0-9, . ,** | Input numbers |
| **Enter / Return** | Push to Stack / Duplicate (if input empty) |
| **Backspace** | Delete last digit in input buffer |
| **Escape** | Clear current input buffer |
| **+, -, *, /** | Arithmetic Operations |
| **=** | Add (Alternative for +) |
| **^** | Power ($x^y$) |
| **Shift + Up** | Move selected stack item UP |
| **Shift + Down** | Move selected stack item DOWN |
| **F2** | Edit selected stack item |
| **Ctrl + Z** | Undo |
| **Ctrl + Shift + Z** | Redo |
| **Ctrl + C** | Copy selected (or top) stack item |
| **Ctrl + V** | Paste number onto stack |

### Function Shortcuts (Single Key)

| Key | Function | Description |
| :--- | :--- | :--- |
| **n** | `neg` | Negate (±) |
| **d** | `dup` | Duplicate top item |
| **w** | `swap` | Swap top two items (x↔y) |
| **[** | `roll↓` | Roll stack down |
| **]** | `roll↑` | Roll stack up |
| **l** | `LASTx` | Push last operand |
| **x** | `drop` | Remove top item |
| **i** | `inv` | 1/x (Reciprocal) |
| **s** | `sin` | Sine |
| **c** | `cos` | Cosine |
| **r** | `root` | N-th Root ($x\sqrt{y}$) |

## Installation

Pre-built binaries are available on the [Releases page](https://github.com/marek2001/RpnCalcQuick/releases).

### AppImage (Linux – Universal)

1. Download the `*.AppImage` file from the latest release.
2. Make it executable and run it:
   ```bash
   chmod +x RpnCalcQuick*.AppImage
   ./RpnCalcQuick*.AppImage
   ```
   *(If your system does not have FUSE installed, run it with `--appimage-extract-and-run`.)*

### Arch Linux

**From the AUR ([`rpncalcquick-git`](https://aur.archlinux.org/packages/rpncalcquick-git)):**
```bash
yay -S rpncalcquick-git
# or
paru -S rpncalcquick-git
```

**From the release package:**
1. Download the `rpncalcquick-git-*.pkg.tar.zst` file from the latest release.
2. Install it with `pacman`:
   ```bash
   sudo pacman -U rpncalcquick-git-*.pkg.tar.zst
   ```

**Or build directly from `PKGBUILD`:**
```bash
git clone https://github.com/marek2001/RpnCalcQuick.git
cd RpnCalcQuick
makepkg -si
```

Once installed, launch it from your application menu (**RpnCalcQuick**) or run `appRpnCalcQuick`.

### Windows

1. Download `RpnCalcQuick-Windows.zip` from the latest release.
2. Extract the ZIP archive to a folder of your choice.
3. Run `appRpnCalcQuick.exe` inside the extracted folder.
   *(Keep all bundled `.dll` files and subfolders next to the `.exe`.)*

## Requirements

* **C++ Compiler:** C++20 standard required.
* **Qt Framework:** Version 6.5 or later (Components: `Quick`, `Qml`, `QuickControls2`, `Widgets`, `Svg`, `Qt.labs.platform`; optional `Test` for unit tests).
* **CMake:** Version 3.21 or later.

## Build Instructions

1.  Clone the repository.
2.  Create a build directory:
    ```bash
    mkdir build
    cd build
    ```
3.  Configure the project:
    ```bash
    cmake ..
    ```
4.  Build the application:
    ```bash
    cmake --build .
    ```
5.  *(Optional)* Run unit tests (when `Qt6::Test` is installed):
    ```bash
    ctest --output-on-failure
    ```

## Usage Example

To calculate `(3 + 4) * 5`:

1.  Type `3`, press `Enter`.
2.  Type `4`, press `+`. (Stack shows `7`)
3.  Type `5`, press `*`. (Stack shows `35`)

To calculate $\sqrt{2}$:

1.  Type `2`, press `Enter`.
2.  Type `2` (for square root) or use the shortcut `r` if the base and root degree are on stack. 
    *(Alternatively: `2` `Enter` `0.5` `^`)*

## License

[GPL-3.0-or-later](LICENSE)

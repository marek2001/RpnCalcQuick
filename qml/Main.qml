import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Native
import RpnCalc.Backend
import QtQml

ApplicationWindow {
    id: win
    width: 360;
    height: 620
    visible: true
    title: "RPN Calculator"
    minimumWidth: 320
    minimumHeight: 540
    maximumWidth: 800
    maximumHeight: 1200
    flags: rpn.alwaysOnTop ? (Qt.Window | Qt.WindowStaysOnTopHint) : Qt.Window

    SystemPalette { id: sysPalette }

    palette.window:          rpn.themeMode === 2 ? "#2b2b2b" : (rpn.themeMode === 1 ? "#f4f4f4" : sysPalette.window)
    palette.windowText:      rpn.themeMode === 2 ? "#eaeaea" : (rpn.themeMode === 1 ? "#1a1a1a" : sysPalette.windowText)
    palette.base:            rpn.themeMode === 2 ? "#1e1e1e" : (rpn.themeMode === 1 ? "#ffffff" : sysPalette.base)
    palette.text:            rpn.themeMode === 2 ? "#f0f0f0" : (rpn.themeMode === 1 ? "#1a1a1a" : sysPalette.text)
    palette.button:          rpn.themeMode === 2 ? "#3a3a3a" : (rpn.themeMode === 1 ? "#e6e6e6" : sysPalette.button)
    palette.buttonText:      rpn.themeMode === 2 ? "#f0f0f0" : (rpn.themeMode === 1 ? "#1a1a1a" : sysPalette.buttonText)
    palette.mid:             rpn.themeMode === 2 ? "#555555" : (rpn.themeMode === 1 ? "#c2c2c2" : sysPalette.mid)
    palette.highlight:       rpn.themeMode === 2 ? "#3d78b2" : (rpn.themeMode === 1 ? "#2f6fb3" : sysPalette.highlight)
    palette.highlightedText: rpn.themeMode === 2 ? "#ffffff" : (rpn.themeMode === 1 ? "#ffffff" : sysPalette.highlightedText)

    RpnEngine {
        id: rpn
        onErrorOccurred: (msg) => ui.showToast(msg)
        onNumberBaseChanged: inputHandler.clear()
    }

    InputHandler {
        id: inputHandler
        decimalSeparator: rpn.decimalSeparator
        numberBase: rpn.numberBase
        onValidationFailed: (msg) => ui.showToast(msg)
    }
    
    DisplayFormatter {
        id: displayFormatter
        numberBase: rpn.numberBase
    }
    
    KeyboardController {
        id: keyboardController
        onKeyPressed: (key) => commandDispatcher.execute(key, keepFocus)
        onNavigationRequested: (delta) => moveSelectedStack(delta)
        onKeypadFocusRequested: ui.focusKeypad()
        onStackEditRequested: {
            if (ui.stackCurrentItem) {
                ui.stackCurrentItem.startEdit();
            }
        }
    }
    
    CommandDispatcher {
        id: commandDispatcher
        rpnEngine: rpn
        inputHandler: inputHandler
    }

    Component.onCompleted: {
        rpn.loadSessionState()
        win.width = rpn.windowWidth
        win.height = rpn.windowHeight
        if (rpn.windowX >= 0 && rpn.windowY >= 0) {
            win.x = rpn.windowX
            win.y = rpn.windowY
        }
        ui.applyExternalStackRatio(rpn.stackRatio)
    }
    onClosing: {
        rpn.windowX = Math.round(win.x)
        rpn.windowY = Math.round(win.y)
        rpn.windowWidth = Math.round(win.width)
        rpn.windowHeight = Math.round(win.height)
        rpn.saveSessionState()
    }
    // =========================================================
    // MENU LOGIC: KDE vs OTHERS
    // =========================================================

    // 1. If we're NOT on KDE, assign the built-in menu bar to the window.
    // If it's not KDE and not Windows -> use built-in bar (QQC2)
    // Otherwise (KDE or Windows) -> null (because we'll use Native)
    menuBar: (!rpn.isKde && Qt.platform.os !== "windows") ? inWindowMenuBar : null

    // Definition of built-in bar (QQC2 - for Cinnamon, GNOME etc.)
    MenuBar {
        id: inWindowMenuBar
        Menu {
            title: "Notation"
            ActionGroup { id: fmtGroupQQC }
            Action { text: "Scientific";  checkable: true; checked: rpn.formatMode === 0;
                ActionGroup.group: fmtGroupQQC; onTriggered: rpn.formatMode = 0 }
            Action { text: "Engineering"; checkable: true; checked: rpn.formatMode === 1;
                ActionGroup.group: fmtGroupQQC; onTriggered: rpn.formatMode = 1 }
            Action { text: "Simple";      checkable: true; checked: rpn.formatMode === 2;
                ActionGroup.group: fmtGroupQQC; onTriggered: rpn.formatMode = 2 }            MenuSeparator { }
            Menu {
                title: "Precision"
                ActionGroup { id: precGroupQQC }
                Action { text: "2";  checkable: true; checked: rpn.precision === 2;
                    ActionGroup.group: precGroupQQC; onTriggered: rpn.precision = 2 }
                Action { text: "4";  checkable: true; checked: rpn.precision === 4;
                    ActionGroup.group: precGroupQQC; onTriggered: rpn.precision = 4 }
                Action { text: "6";  checkable: true; checked: rpn.precision === 6;
                    ActionGroup.group: precGroupQQC; onTriggered: rpn.precision = 6 }
                Action { text: "8";  checkable: true; checked: rpn.precision === 8;
                    ActionGroup.group: precGroupQQC; onTriggered: rpn.precision = 8 }
                Action { text: "10"; checkable: true; checked: rpn.precision === 10;
                    ActionGroup.group: precGroupQQC; onTriggered: rpn.precision = 10 }
                Action { text: "15"; checkable: true; checked: rpn.precision === 15;
                    ActionGroup.group: precGroupQQC; onTriggered: rpn.precision = 15 }
            }
        }
        Menu {
            title: "Stack"
            Action { text: "Sum (Σ)"; enabled: ui.stackCount > 0; onTriggered: rpn.sumStack() }
            Action { text: "Average (avg)"; enabled: ui.stackCount > 0; onTriggered: rpn.avgStack() }
            Action { text: "Min"; enabled: ui.stackCount > 0; onTriggered: rpn.minStack() }
            Action { text: "Max"; enabled: ui.stackCount > 0; onTriggered: rpn.maxStack() }
            MenuSeparator { }
            Action { text: "Memory Registers…"; onTriggered: memoryDialog.open() }
            MenuSeparator { }
            Menu {
                title: "Constants"
                Action { text: "c (Speed of light)"; onTriggered: rpn.pushConstant("c") }
                Action { text: "h (Planck constant)"; onTriggered: rpn.pushConstant("h") }
                Action { text: "G (Gravitational constant)"; onTriggered: rpn.pushConstant("G") }
                Action { text: "Nₐ (Avogadro constant)"; onTriggered: rpn.pushConstant("NA") }
                Action { text: "kB (Boltzmann constant)"; onTriggered: rpn.pushConstant("kB") }
                Action { text: "g (Standard gravity)"; onTriggered: rpn.pushConstant("g") }
            }
        }
        Menu {
            title: "History"
            Action { text: "Clear history"; onTriggered: rpn.clearHistory() }
        }
        Menu {
            title: "Edit"
            Action { text: "Undo"; shortcut: "Ctrl+Z"; enabled: rpn.canUndo; onTriggered: rpn.undo() }
            Action { text: "Redo"; shortcut: "Ctrl+Shift+Z"; enabled: rpn.canRedo; onTriggered: rpn.redo() }
            MenuSeparator { }
            Action { text: "Copy"; shortcut: "Ctrl+C"; enabled: ui.stackCount > 0; onTriggered: win.copyCurrent() }
            Action { text: "Paste"; shortcut: "Ctrl+V"; onTriggered: win.pasteNumber() }
        }
        Menu {
            title: "View"
            Action { text: "Always on Top"; checkable: true; checked: rpn.alwaysOnTop; onTriggered: rpn.alwaysOnTop = !rpn.alwaysOnTop }
            MenuSeparator { }
            Menu {
                title: "Theme"
                ActionGroup { id: themeGroupQQC }
                Action { text: "System"; checkable: true; checked: rpn.themeMode === 0;
                    ActionGroup.group: themeGroupQQC; onTriggered: rpn.themeMode = 0 }
                Action { text: "Light"; checkable: true; checked: rpn.themeMode === 1;
                    ActionGroup.group: themeGroupQQC; onTriggered: rpn.themeMode = 1 }
                Action { text: "Dark"; checkable: true; checked: rpn.themeMode === 2;
                    ActionGroup.group: themeGroupQQC; onTriggered: rpn.themeMode = 2 }
            }
        }
        Menu {
            title: "Help"
            Action { text: "Keyboard Shortcuts"; onTriggered: shortcutsDialog.open() }
            MenuSeparator { }
            Action { text: "Open GitHub Repository";
                onTriggered: Qt.openUrlExternally("https://github.com/marek2001/RpnCalcQuick/") }
            Action { text: "Instructions";
                onTriggered: Qt.openUrlExternally("https://github.com/marek2001/RpnCalcQuick/#readme") }
            MenuSeparator { }
            Action { text: "About"; onTriggered: aboutDialog.open() }
        }
    }

    // 2. If we ARE on KDE, load the native menu bar (Global Menu).
    Loader {
        active: rpn.isKde || Qt.platform.os === "windows"
        sourceComponent: Native.MenuBar {
            Native.Menu {
                title: "Notation"
                Native.MenuItemGroup { id: fmtGroupNative; exclusive: true }
                Native.MenuItem { text: "Scientific";  checkable: true; checked: rpn.formatMode === 0;
                    group: fmtGroupNative; onTriggered: rpn.formatMode = 0 }
                Native.MenuItem { text: "Engineering"; checkable: true; checked: rpn.formatMode === 1;
                    group: fmtGroupNative; onTriggered: rpn.formatMode = 1 }
                Native.MenuItem { text: "Simple";      checkable: true; checked: rpn.formatMode === 2;
                    group: fmtGroupNative; onTriggered: rpn.formatMode = 2 }                Native.MenuSeparator { }
                Native.Menu {
                    title: "Precision"
                    Native.MenuItemGroup { id: precGroupNative; exclusive: true }
                    Native.MenuItem { text: "2";  checkable: true; checked: rpn.precision === 2;
                        group: precGroupNative; onTriggered: rpn.precision = 2 }
                    Native.MenuItem { text: "4";  checkable: true; checked: rpn.precision === 4;
                        group: precGroupNative; onTriggered: rpn.precision = 4 }
                    Native.MenuItem { text: "6";  checkable: true; checked: rpn.precision === 6;
                        group: precGroupNative; onTriggered: rpn.precision = 6 }
                    Native.MenuItem { text: "8";  checkable: true; checked: rpn.precision === 8;
                        group: precGroupNative; onTriggered: rpn.precision = 8 }
                    Native.MenuItem { text: "10"; checkable: true; checked: rpn.precision === 10;
                        group: precGroupNative; onTriggered: rpn.precision = 10 }
                    Native.MenuItem { text: "15"; checkable: true; checked: rpn.precision === 15;
                        group: precGroupNative; onTriggered: rpn.precision = 15 }
                }
            }
            Native.Menu {
                title: "Stack"
                Native.MenuItem { text: "Sum (Σ)"; enabled: ui.stackCount > 0; onTriggered: rpn.sumStack() }
                Native.MenuItem { text: "Average (avg)"; enabled: ui.stackCount > 0; onTriggered: rpn.avgStack() }
                Native.MenuItem { text: "Min"; enabled: ui.stackCount > 0; onTriggered: rpn.minStack() }
                Native.MenuItem { text: "Max"; enabled: ui.stackCount > 0; onTriggered: rpn.maxStack() }
                Native.MenuSeparator { }
                Native.MenuItem { text: "Memory Registers…"; onTriggered: memoryDialog.open() }
                Native.MenuSeparator { }
                Native.Menu {
                    title: "Constants"
                    Native.MenuItem { text: "c (Speed of light)"; onTriggered: rpn.pushConstant("c") }
                    Native.MenuItem { text: "h (Planck constant)"; onTriggered: rpn.pushConstant("h") }
                    Native.MenuItem { text: "G (Gravitational constant)"; onTriggered: rpn.pushConstant("G") }
                    Native.MenuItem { text: "Nₐ (Avogadro constant)"; onTriggered: rpn.pushConstant("NA") }
                    Native.MenuItem { text: "kB (Boltzmann constant)"; onTriggered: rpn.pushConstant("kB") }
                    Native.MenuItem { text: "g (Standard gravity)"; onTriggered: rpn.pushConstant("g") }
                }
            }
            Native.Menu {
                title: "History"
                Native.MenuItem { text: "Clear history"; onTriggered: rpn.clearHistory() }
            }
            Native.Menu {
                title: "Edit"
                Native.MenuItem { text: "Undo"; shortcut: "Ctrl+Z"; enabled: rpn.canUndo; onTriggered: rpn.undo() }
                Native.MenuItem { text: "Redo"; shortcut: "Ctrl+Shift+Z"; enabled: rpn.canRedo;
                    onTriggered: rpn.redo() }
                Native.MenuSeparator { }
                Native.MenuItem { text: "Copy"; shortcut: "Ctrl+C"; enabled: ui.stackCount > 0;
                    onTriggered: win.copyCurrent() }
                Native.MenuItem { text: "Paste"; shortcut: "Ctrl+V";
                    onTriggered: win.pasteNumber() }
            }
            Native.Menu {
                title: "View"
                Native.MenuItem { text: "Always on Top"; checkable: true; checked: rpn.alwaysOnTop;
                    onTriggered: rpn.alwaysOnTop = !rpn.alwaysOnTop }
                Native.MenuSeparator { }
                Native.Menu {
                    title: "Theme"
                    Native.MenuItemGroup { id: themeGroupNative; exclusive: true }
                    Native.MenuItem { text: "System"; checkable: true; checked: rpn.themeMode === 0;
                        group: themeGroupNative; onTriggered: rpn.themeMode = 0 }
                    Native.MenuItem { text: "Light"; checkable: true; checked: rpn.themeMode === 1;
                        group: themeGroupNative; onTriggered: rpn.themeMode = 1 }
                    Native.MenuItem { text: "Dark"; checkable: true; checked: rpn.themeMode === 2;
                        group: themeGroupNative; onTriggered: rpn.themeMode = 2 }
                }
            }
            Native.Menu {
                title: "Help"
                Native.MenuItem { text: "Keyboard Shortcuts"; onTriggered: shortcutsDialog.open() }
                Native.MenuSeparator { }
                Native.MenuItem { text: "Open GitHub Repository";
                    onTriggered: Qt.openUrlExternally("https://github.com/marek2001/RpnCalcQuick/") }
                Native.MenuItem { text: "Instructions";
                    onTriggered: Qt.openUrlExternally("https://github.com/marek2001/RpnCalcQuick/#readme") }
                Native.MenuSeparator { }
                Native.MenuItem { text: "About"; onTriggered: aboutDialog.open() }
            }
        }
    }

    Native.MessageDialog {
        id: aboutDialog
        title: "About RPN Calculator"
        text: "RPN Calculator v1.0.0 (Qt Quick)\nBuilt with C++20 and Qt Quick Controls."
        buttons: Native.MessageDialog.Ok
    }

    Dialog {
        id: memoryDialog
        title: "Memory Registers (M0–M9)"
        modal: true
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 340)
        height: Math.min(parent.height - 60, 440)
        standardButtons: Dialog.Close

        ColumnLayout {
            anchors.fill: parent
            spacing: 8

            ScrollView {
                id: memoryScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                ColumnLayout {
                    width: memoryScroll.availableWidth
                    spacing: 4

                    Repeater {
                        model: rpn.memorySummary
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Label {
                                text: "M" + modelData.index
                                font.family: "Monospace"
                                font.bold: true
                                Layout.preferredWidth: 28
                            }
                            Label {
                                text: modelData.display
                                font.family: "Monospace"
                                opacity: modelData.hasValue ? 1.0 : 0.45
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            ToolButton {
                                text: "STO"
                                enabled: ui.stackCount > 0
                                onClicked: rpn.storeMemory(modelData.index)
                            }
                            ToolButton {
                                text: "RCL"
                                enabled: modelData.hasValue
                                onClicked: rpn.recallMemory(modelData.index)
                            }
                            ToolButton {
                                text: "✕"
                                enabled: modelData.hasValue
                                onClicked: rpn.clearMemory(modelData.index)
                            }
                        }
                    }
                }
            }

            Button {
                text: "Clear All Memory"
                Layout.fillWidth: true
                onClicked: rpn.clearAllMemory()
            }
        }
    }

    Dialog {
        id: shortcutsDialog
        title: "Keyboard Shortcuts"
        modal: true
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 340)
        height: Math.min(parent.height - 60, 460)
        standardButtons: Dialog.Close

        ScrollView {
            id: shortcutsScroll
            anchors.fill: parent
            clip: true

            Text {
                width: shortcutsScroll.availableWidth
                color: win.palette.text
                font.family: "Monospace"
                font.pointSize: 9
                wrapMode: Text.Wrap
                text: [
                    "0-9, ., ,      Input number",
                    "Enter/Return   Push / duplicate",
                    "Backspace      Delete last digit",
                    "Escape         Clear input buffer",
                    "+ - * / =      Arithmetic (+ alt: =)",
                    "^              Power (x^y)",
                    "Shift+Up/Down  Move selected item",
                    "F2             Edit selected item",
                    "Ctrl+Z         Undo",
                    "Ctrl+Shift+Z   Redo",
                    "Ctrl+C / V     Copy / Paste",
                    "",
                    "--- Single-Key Functions ---",
                    "n   neg (±)     d   dup",
                    "w   swap (x↔y)  x   drop",
                    "[   roll↓       ]   roll↑",
                    "l   LASTx       i   1/x",
                    "s   sin         c   cos",
                    "r   root (x√y)"
                ].join("\n")
            }
        }
    }


    MainForm {
        id: ui
        anchors.fill: parent
        focus: true

        inputText: inputHandler.text
        displayText: displayFormatter.formatNumber(inputHandler.text)
        stackModel: rpn.stackModel
        historyModel: rpn.historyModel
        historyText: rpn.historyText
        decimalSeparator: rpn.decimalSeparator
        canUndo: rpn.canUndo
        canRedo: rpn.canRedo
        hasLastX: rpn.hasLastX
        lastXDisplay: rpn.lastXDisplay
        numberBase: rpn.numberBase
        stackRatio: rpn.stackRatio

        onInputTextChanged: {
            if (inputText !== inputHandler.text) {
                inputHandler.setText(inputText);
            }
        }
        
        onInputEnter: commandDispatcher.doEnter(keepFocus)
        onKeypadAction: (key) => handleKeypadTrigger(key)
        onKeyPressed: (event) => keyboardController.handleKeyEvent(event, isStackEditing)
        
        onStackRemoveRequest: (idx) => removeStackAt(idx)
        onStackMoveRequest: (delta) => moveSelectedStack(delta)
        onStackValueSet: (row, text) => rpn.modifyStackValue(row, text)

        onPushPi: rpn.pushPi()
        onPushE: rpn.pushE()
        onUndoRequest: rpn.undo()
        onRedoRequest: rpn.redo()
        onSwapRequest: commandDispatcher.doOp(keepFocus, rpn.swap)
        onRollDownRequest: commandDispatcher.doOp(keepFocus, rpn.rollDown)
        onRollUpRequest: commandDispatcher.doOp(keepFocus, rpn.rollUp)
        onLastXRequest: keepFocus(function() { rpn.pushLastX() })
        onSumStackRequest: commandDispatcher.doOp(keepFocus, rpn.sumStack)
        onAvgStackRequest: commandDispatcher.doOp(keepFocus, rpn.avgStack)
        onNumberBaseRequested: (base) => { rpn.numberBase = base }
        onHistoryItemActivated: (row) => rpn.pushHistoryResult(row)
        onStackRatioChangedByUser: (ratio) => rpn.stackRatio = ratio

        onClearAllRequest: {
            inputHandler.clear()
            rpn.clearAll()
        }
        onClearHistoryRequest: rpn.clearHistory()
        stackChangeCallback: (row, text) => rpn.modifyStackValue(row, text)
    }

    // --- LOGIC ---
    function copyCurrent() {
        const row = (ui.stackCurrentIndex >= 0) ? ui.stackCurrentIndex : 0
        if (rpn.copyToClipboard(row)) {
            ui.showToast("Copied to clipboard")
        }
    }

    function pasteNumber() {
        if (!rpn.pasteFromClipboard()) {
            ui.showToast("Clipboard does not contain a valid number")
        }
    }
    function keepFocus(doWork) {
        const prev = win.activeFocusItem;
        doWork();
        if (prev && prev !== ui.inputItem && win.activeFocusItem === ui.inputItem) {
            prev.forceActiveFocus();
        }
    }

    function handleKeypadTrigger(k) {
        if (!k) return;
        const commandKey = (k.type === "char" && k.label === rpn.decimalSeparator) ? "DECIMAL" : k.label;
        commandDispatcher.execute(commandKey, keepFocus);
    }

    function removeStackAt(row) {
        if (row < 0 || row >= ui.stackCount) return
        const cur = ui.stackCurrentIndex
        if (!rpn.removeStackAt(row)) return
        if (ui.stackCount === 0) ui.stackCurrentIndex = -1
        else if (cur >= row) ui.stackCurrentIndex = Math.max(0, cur - 1)
        ui.ensureStackVisible(ui.stackCurrentIndex)
    }

    function moveSelectedStack(delta) {
        const i = ui.stackCurrentIndex
        if (i < 0) return
        if (delta < 0) {
            if (rpn.moveStackUp(i)) ui.stackCurrentIndex = i - 1
        } else {
            if (rpn.moveStackDown(i)) ui.stackCurrentIndex = i + 1
        }
        ui.ensureStackVisible(ui.stackCurrentIndex)
    }
    
    readonly property bool allowGlobalTyping: !ui.isStackEditing

    // --- GLOBAL KEYBOARD SHORTCUTS ---

    // 1. Stack navigation
    Shortcut { sequence: "Shift+Up";   context: Qt.ApplicationShortcut;
        enabled: !ui.isStackEditing && ui.stackCurrentIndex > 0; onActivated: win.moveSelectedStack(-1) }
    Shortcut { sequence: "Shift+Down"; context: Qt.ApplicationShortcut;
        enabled: !ui.isStackEditing && ui.stackCurrentIndex >= 0 && ui.stackCurrentIndex < ui.stackCount - 1;
        onActivated: win.moveSelectedStack(+1) }

    // 2. ENTER
    Shortcut {
        sequence: "Return"
        context: Qt.ApplicationShortcut
        enabled: !ui.isStackEditing
        onActivated: ui.simulatePress("ENTER")
    }
    Shortcut {
        sequence: "Enter"
        context: Qt.ApplicationShortcut
        enabled: !ui.isStackEditing
        onActivated: ui.simulatePress("ENTER")
    }

    // 3. Backspace
    Shortcut {
        sequence: "Backspace"
        context: Qt.ApplicationShortcut
        enabled: win.allowGlobalTyping
        onActivated: ui.simulatePress("BACK")
    }

    // 4. Digits 0-9
    Repeater {
        model: 10
        delegate: Item {
            visible: false
            Shortcut {
                sequence: modelData.toString()
                context: Qt.ApplicationShortcut
                enabled: win.allowGlobalTyping
                onActivated: ui.simulatePress(modelData.toString())
            }
        }
    }

    // 5. Decimal separators
    Shortcut { sequence: "."; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress(".") }
    Shortcut { sequence: ","; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress(",") }

    // 6. Undo / Redo
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; onActivated: rpn.undo() }
    Shortcut { sequences: [StandardKey.Redo]; context: Qt.ApplicationShortcut; onActivated: rpn.redo() }

    // 7. Operators (+, -, *, /)
    Shortcut { sequence: "="; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("+") }
    Shortcut { sequence: "+"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("+") }
    Shortcut { sequence: "-"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("-") }
    Shortcut { sequence: "*"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("*") }
    Shortcut { sequence: "/"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("/") }
    Shortcut { sequence: "^"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("^") }

    // Numpad words
    Shortcut { sequence: "Multiply"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("*") }
    Shortcut { sequence: "Divide";   context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("/") }
    Shortcut { sequence: "Add";      context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("+") }
    Shortcut { sequence: "Subtract"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("-") }

    // 8. Letters / Functions
    Shortcut { sequence: "s"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("s") }
    Shortcut { sequence: "c"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: rpn.numberBase === 1 ? commandDispatcher.execute("C", keepFocus) : ui.simulatePress("c") }
    Shortcut { sequence: "n"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("n") }
    Shortcut { sequence: "d"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: rpn.numberBase === 1 ? commandDispatcher.execute("D", keepFocus) : ui.simulatePress("d") }
    Shortcut { sequence: "a"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping && rpn.numberBase === 1;
        onActivated: commandDispatcher.execute("A", keepFocus) }
    Shortcut { sequence: "b"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping && rpn.numberBase === 1;
        onActivated: commandDispatcher.execute("B", keepFocus) }
    Shortcut { sequence: "e"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping && rpn.numberBase === 1;
        onActivated: commandDispatcher.execute("E", keepFocus) }
    Shortcut { sequence: "f"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping && rpn.numberBase === 1;
        onActivated: commandDispatcher.execute("F", keepFocus) }
    Shortcut { sequence: "x"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("x") }
    Shortcut { sequence: "r"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("r") }
    Shortcut { sequence: "i"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: ui.simulatePress("i") }
    Shortcut { sequence: "w"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: commandDispatcher.execute("swap", keepFocus) }
    Shortcut { sequence: "l"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: commandDispatcher.execute("LASTx", keepFocus) }
    Shortcut { sequence: "["; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: commandDispatcher.execute("roll↓", keepFocus) }
    Shortcut { sequence: "]"; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: commandDispatcher.execute("roll↑", keepFocus) }

    // 9. Clipboard
    Shortcut { sequences: [StandardKey.Copy]; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: win.copyCurrent() }
    Shortcut { sequences: [StandardKey.Paste]; context: Qt.ApplicationShortcut; enabled: win.allowGlobalTyping;
        onActivated: win.pasteNumber() }
}
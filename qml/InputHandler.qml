import QtQuick

// Manages input text state and validation
QtObject {
    id: handler
    
    property string text: ""
    property string decimalSeparator: "."
    property int maxDigits: 15
    property int numberBase: 0 // 0=DEC, 1=HEX, 2=BIN, 3=OCT
    
    signal validationFailed(string message)
    
    function appendChar(character) {
        if (numberBase === 1) { // HEX
            const ch = character.toUpperCase();
            if (!/^[0-9A-F]$/.test(ch)) return false;
            if (text.length >= 16) {
                validationFailed("Maximum HEX length (16 digits)");
                return false;
            }
            text += ch;
            return true;
        }
        if (numberBase === 2) { // BIN
            if (character !== "0" && character !== "1") return false;
            if (text.length >= 64) {
                validationFailed("Maximum BIN length (64 bits)");
                return false;
            }
            text += character;
            return true;
        }
        if (numberBase === 3) { // OCT
            if (!/^[0-7]$/.test(character)) return false;
            if (text.length >= 22) {
                validationFailed("Maximum OCT length (22 digits)");
                return false;
            }
            text += character;
            return true;
        }

        const isDecimal = (character === "." || character === "," || character === decimalSeparator);
        if (isDecimal) {
            if (text.indexOf(".") >= 0 || text.indexOf(",") >= 0 || text.indexOf(decimalSeparator) >= 0) {
                return false;
            }
            text += decimalSeparator;
            return true;
        }
        const isDigit = /[0-9]/.test(character);
        if (isDigit) {
            const currentDigits = text.replace(/[^0-9]/g, "").length;
            if (currentDigits >= maxDigits) {
                validationFailed("Maximum precision (15 digits)");
                return false;
            }
        }
        text += character;
        return true;
    }
    
    function backspace() {
        if (text.length > 0) {
            text = text.slice(0, -1);
        }
    }
    
    function clear() {
        text = "";
    }
    
    function setText(newText) {
        text = newText;
    }
}

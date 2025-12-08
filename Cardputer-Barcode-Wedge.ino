/*
 * Cardputer Barcode Wedge
 * 
 * Author: Douglas Rubim
 * GitHub: https://github.com/douglasrubims
 */

#include "M5Cardputer.h"
#include "USB.h"
#include "USBHIDKeyboard.h"
#include "FS.h"
#include "SD.h"
#include "SPI.h"

USBHIDKeyboard Keyboard;

const String defaultCode = "827212654851";
String currentCode = defaultCode;
bool sdAvailable = false;
const char* CODE_FILE = "/wedge.txt";

uint32_t lastEnterMs = 0;
const uint32_t ENTER_DEBOUNCE_MS = 250;

bool codeNeedsSave = false;
uint32_t lastCodeChangeMs = 0;
const uint32_t SAVE_DEBOUNCE_MS = 500;

String toastMessage = "";
uint16_t toastColor = 0x07E0;
uint32_t toastStartMs = 0;
const uint32_t TOAST_DURATION_MS = 1500;

void beepOK() { M5Cardputer.Speaker.tone(1000, 60); }

bool initSD() {
  if (!SD.begin()) {
    return false;
  }
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    return false;
  }
  return true;
}

String loadCodeFromSD() {
  if (!sdAvailable) return "";
  
  File file = SD.open(CODE_FILE, FILE_READ);
  if (!file) {
    return "";
  }
  
  String code = "";
  while (file.available()) {
    char c = file.read();
    if (c == '\n' || c == '\r') break;
    code += c;
  }
  file.close();
  
  return code;
}

void saveCodeToSD(const String& code) {
  if (!sdAvailable) return;
  
  File file = SD.open(CODE_FILE, FILE_WRITE);
  if (!file) {
    return;
  }
  
  file.print(code);
  file.close();
}

void scheduleSave() {
  codeNeedsSave = true;
  lastCodeChangeMs = millis();
}

void drawFitCenter(const String& text, int y, int maxSize, int minSize, uint16_t color, int padding = 8) {
  int cx = M5Cardputer.Display.width() / 2;
  int avail = M5Cardputer.Display.width() - padding * 2;
  int size = maxSize;
  
  while (size >= minSize) {
    M5Cardputer.Display.setTextSize(size);
    int w = M5Cardputer.Display.textWidth(text);
    if (w <= avail) break;
    size--;
  }
  
  if (size < minSize) {
    size = minSize;
    M5Cardputer.Display.setTextSize(size);
    
    int charWidth = M5Cardputer.Display.textWidth("0");
    int charsPerLine = avail / charWidth;
    if (charsPerLine < 1) charsPerLine = 1;
    
    int lineHeight = 8 * size;
    int totalLines = (text.length() + charsPerLine - 1) / charsPerLine;
    int centerLineIndex = totalLines / 2;
    int startY = y - (centerLineIndex * lineHeight);
    
    M5Cardputer.Display.setTextDatum(top_center);
    M5Cardputer.Display.setTextColor(color);
    
    for (int i = 0; i < totalLines; i++) {
      int startIdx = i * charsPerLine;
      int endIdx = (startIdx + charsPerLine < text.length()) ? startIdx + charsPerLine : text.length();
      String line = text.substring(startIdx, endIdx);
      int lineY = startY + (i * lineHeight);
      M5Cardputer.Display.drawString(line, cx, lineY);
    }
  } else {
    M5Cardputer.Display.setTextDatum(top_center);
    M5Cardputer.Display.setTextColor(color);
    M5Cardputer.Display.drawString(text, cx, y);
  }
}

void showToast(const String& message, uint16_t color) {
  toastMessage = message;
  toastColor = color;
  toastStartMs = millis();
}

void drawToast() {
  if (toastMessage.isEmpty()) return;
  
  const int cx = M5Cardputer.Display.width() / 2;
  const int toastY = 60;
  const int padding = 12;
  const int lineHeight = 20;
  
  M5Cardputer.Display.setTextSize(2);
  int textWidth = M5Cardputer.Display.textWidth(toastMessage);
  int boxWidth = textWidth + padding * 2;
  int boxHeight = lineHeight + padding * 2;
  int boxX = cx - boxWidth / 2;
  int boxY = toastY - padding;
  int textCenterY = boxY + boxHeight / 2;
  
  M5Cardputer.Display.fillRect(boxX, boxY, boxWidth, boxHeight, 0x0000);
  M5Cardputer.Display.drawRect(boxX, boxY, boxWidth, boxHeight, toastColor);
  
  M5Cardputer.Display.setTextDatum(middle_center);
  M5Cardputer.Display.setTextColor(toastColor);
  M5Cardputer.Display.drawString(toastMessage, cx, textCenterY);
  M5Cardputer.Display.setTextDatum(top_center);
}

void drawUI() {
  M5Cardputer.Display.clear();
  const int cx = M5Cardputer.Display.width() / 2;
  const int bottom = M5Cardputer.Display.height();
  M5Cardputer.Display.setTextDatum(top_center);
  M5Cardputer.Display.setTextFont(&fonts::Font0);
  M5Cardputer.Display.setTextColor(0x07E0);
  M5Cardputer.Display.setTextSize(2);
  M5Cardputer.Display.drawString("USB Barcode Wedge", cx, 6);
  M5Cardputer.Display.setTextColor(0xFFFF);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.drawString("Value", cx, 28);
  int valueY = 46;
  drawFitCenter(currentCode.length() ? currentCode : "(empty)", valueY, 4, 1, 0xFFE0, 8);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.setTextColor(0xC67F);
  M5Cardputer.Display.drawString("Type 0-9  |  Enter=send", cx, bottom - 38);
  M5Cardputer.Display.drawString("Backspace=del  |  Hold Backspace=clear", cx, bottom - 26);
  M5Cardputer.Display.setTextColor(0x4208);
  M5Cardputer.Display.drawString("github.com/douglasrubims", cx, bottom - 14);
  
  drawToast();
}

inline char hidDigit(uint8_t hid, bool numpad) {
  if (!numpad) {
    if (hid >= 0x1E && hid <= 0x26) return char('1' + (hid - 0x1E));
    if (hid == 0x27) return '0';
    return 0;
  } else {
    if (hid >= 0x59 && hid <= 0x61) return char('1' + (hid - 0x59));
    if (hid == 0x62) return '0';
    return 0;
  }
}

void sendCode(const String &code) {
  if (code.isEmpty()) return;
  Keyboard.print(code);
  beepOK();
  saveCodeToSD(code);
  showToast("Sent", 0x07E0);
  drawUI();
}

bool backspaceDown = false;
bool backspaceCleared = false;
uint32_t backspaceDownMs = 0;
const uint32_t BACKSPACE_CLEAR_MS = 700;

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Speaker.begin();
  M5Cardputer.Speaker.setVolume(200);
  Keyboard.begin();
  USB.begin();
  Serial.begin(115200);
  
  sdAvailable = initSD();

  if (sdAvailable) {
    String savedCode = loadCodeFromSD();

    if (savedCode.length() > 0) currentCode = savedCode;
  }
  
  drawUI();
}

void loop() {
  M5Cardputer.update();
  if (M5Cardputer.Keyboard.isChange()) {
    if (M5Cardputer.Keyboard.isPressed()) {
      Keyboard_Class::KeysState ks = M5Cardputer.Keyboard.keysState();
      bool pressedEnter = false;
      bool appendedDigit = false;
      bool backspaceNow = false;
      for (auto hid : ks.hid_keys) {
        if (hid == 0x28) pressedEnter = true;
        else if (hid == 0x2A) backspaceNow = true;
        char d = hidDigit(hid, false);
        if (d) { currentCode += d; appendedDigit = true; continue; }
        d = hidDigit(hid, true);
        if (d) { currentCode += d; appendedDigit = true; continue; }
      }
      if (backspaceNow && !backspaceDown) {
        backspaceDown = true;
        backspaceCleared = false;
        backspaceDownMs = millis();
        if (currentCode.length()) currentCode.remove(currentCode.length() - 1);
        scheduleSave();
        drawUI();
      }
      if (pressedEnter) {
        uint32_t now = millis();
        if (now - lastEnterMs > ENTER_DEBOUNCE_MS) {
          lastEnterMs = now;
          sendCode(currentCode);
        }
      } else if (appendedDigit) {
        scheduleSave();
        drawUI();
      }
    } else {
      if (backspaceDown) {
        backspaceDown = false;
        backspaceCleared = false;
      }
    }
  }
  if (backspaceDown && !backspaceCleared) {
    uint32_t held = millis() - backspaceDownMs;

    if (held >= BACKSPACE_CLEAR_MS) {
      currentCode = "";
      backspaceCleared = true;
      saveCodeToSD(currentCode);
      codeNeedsSave = false;
      showToast("Cleared", 0xF800);
      drawUI();
    }
  }
  
  if (codeNeedsSave) {
    uint32_t elapsed = millis() - lastCodeChangeMs;

    if (elapsed >= SAVE_DEBOUNCE_MS) {
      saveCodeToSD(currentCode);
      codeNeedsSave = false;
    }
  }
  
  if (!toastMessage.isEmpty()) {
    uint32_t elapsed = millis() - toastStartMs;
    if (elapsed >= TOAST_DURATION_MS) {
      toastMessage = "";
      drawUI();
    }
  }
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's' || c == 'S') sendCode(currentCode);
  }
}

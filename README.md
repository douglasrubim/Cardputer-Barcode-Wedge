# Cardputer Barcode Wedge

A simple **barcode scanner simulator** for the [M5Stack Cardputer](https://shop.m5stack.com/products/m5stack-cardputer-kit-w-m5stamps3) (ESP32-S3).  
It turns your Cardputer into a **USB HID keyboard** that "types" barcode numbers into any connected host (PC, POS system, etc).

---

## ✨ Features

- **Default value**: starts with a pre-configured code (`827212654851`).
- **Type numbers** directly on the Cardputer's keyboard to change the current value.
- **Enter**: sends the current value as keyboard input.
- **Backspace**: deletes the last digit.
- **Hold Backspace** (0.7s): clears the entire value.
- **Adaptive display**: 
  - Font size shrinks automatically for longer numbers
  - Automatically wraps to multiple lines when needed
  - Text remains centered vertically even when wrapped
- **Toast notifications**: 
  - ✅ *Sent* (in green) appears as an overlay after sending
  - ❌ *Cleared* (in red) appears as an overlay after clearing
  - Toasts automatically disappear after 1.5 seconds
- **SD Card persistence** (optional):
  - Automatically saves the last used code to SD card (`/wedge.txt`)
  - Loads the saved code on startup if SD card is available
  - Smart debounce system prevents performance issues during typing
  - Works seamlessly even without SD card (falls back to default code)
- **Audio feedback**: short beep on send.

---

## 🖥️ How it works

The Cardputer emulates a USB keyboard using the ESP32-S3 native USB HID.  
When you press **Enter**, it sends the current number as if typed on a normal barcode scanner.

This allows you to test barcode input fields in POS software, ERP systems, or any app that accepts keyboard input.

---

## ⌨️ Controls

| Key             | Action                       |
|-----------------|------------------------------|
| `0–9`           | Append digit to current value|
| `Enter`         | Send current value           |
| `Backspace`     | Delete last digit            |
| `Hold Backspace`| Clear entire value           |

---

## 🚀 Getting Started

### Requirements
- **M5Stack Cardputer (StampS3 / ESP32-S3)**
- Arduino IDE with:
  - **ESP32 Board Support** (≥ v2.0.7)
  - Libraries: [M5Cardputer](https://github.com/m5stack/M5Cardputer), [M5Unified](https://github.com/m5stack/M5Unified), [M5GFX](https://github.com/m5stack/M5GFX)

### Upload

#### Option 1: Arduino IDE
1. Clone this repository.
2. Open `Cardputer-Barcode-Wedge.ino` in Arduino IDE.
3. Select **M5Cardputer** as board and enable **USB CDC On Boot**.
4. Upload to the Cardputer via USB-C.

#### Option 2: Arduino CLI (Command Line)
1. Install [Arduino CLI](https://arduino.github.io/arduino-cli/).
2. Install ESP32 board support:
   ```bash
   arduino-cli core install esp32:esp32
   ```
3. Install required libraries:
   ```bash
   arduino-cli lib install "M5Cardputer"
   arduino-cli lib install "M5Unified"
   arduino-cli lib install "M5GFX"
   ```
4. Use the provided makefile for easy compilation and upload:
   ```bash
   # Compile the project
   make compile
   
   # Upload to device (adjust PORT in makefile if needed)
   make upload
   
   # Compile and upload in one command
   make all
   
   # Open serial monitor
   make monitor
   
   # Clean build files
   make clean
   
   # Show available commands
   make help
   ```

   **Note**: Update the `PORT` variable in the makefile to match your device's serial port (e.g., `/dev/cu.usbmodem11301` on macOS, `COM3` on Windows).

#### Makefile Configuration
The project includes a makefile with the following configurable variables:
- `PROJECT_NAME`: Project name (Cardputer-Barcode-Wedge)
- `FQBN`: Fully Qualified Board Name (esp32:esp32:m5stack_cardputer)
- `PORT`: Serial port for uploads (adjust for your system)
- `BAUD`: Serial monitor baud rate (115200)
- `SRC_DIR`: Source directory (current directory)

Available makefile targets:
- `all`: Compile and upload in sequence
- `compile`: Compile the Arduino sketch
- `upload`: Upload compiled binary to device
- `monitor`: Open serial monitor
- `clean`: Remove build artifacts
- `help`: Show available commands

---

## 📷 Preview

```
USB Barcode Wedge
Value
827212654851
[Sent]  ← Toast notification overlay
```

*(Display adapts font size and wraps to multiple lines when needed. Toast notifications appear as overlays and disappear automatically.)*

---

## 🔧 Customization

- Change the **default code** by editing:
  ```cpp
  const String defaultCode = "827212654851";
  ```

- Adjust the **long-press clear time**:
  ```cpp
  const uint32_t BACKSPACE_CLEAR_MS = 700; // milliseconds
  ```

- Adjust the **toast notification duration**:
  ```cpp
  const uint32_t TOAST_DURATION_MS = 1500; // milliseconds
  ```

- Adjust the **SD save debounce delay** (time to wait after last change before saving):
  ```cpp
  const uint32_t SAVE_DEBOUNCE_MS = 500; // milliseconds
  ```

- Change the **SD card filename**:
  ```cpp
  const char* CODE_FILE = "/wedge.txt";
  ```

---

## 💾 SD Card Support

The application automatically detects and uses an SD card if available:

- **Automatic detection**: On startup, the app checks for an SD card
- **Auto-save**: The current code is automatically saved to `/wedge.txt`:
  - Immediately when sending a code (Enter)
  - Immediately when clearing (Hold Backspace)
  - After 500ms of inactivity when typing (debounced to prevent lag)
- **Auto-load**: On startup, if an SD card is present and contains a saved code, it will be loaded automatically
- **Graceful fallback**: If no SD card is present, the app works normally with the default code

**Note**: SD card support is optional. The app works perfectly without an SD card.

---

## 🛠️ Future Ideas

* **Bluetooth HID mode**: Wireless barcode wedge without USB cable
* **Code history**: Save and navigate through recently sent codes, with ability to resend from history
* **Pre-programmed codes (macros)**: Save favorite codes to SD card, assign keyboard shortcuts to send saved codes, menu to manage saved codes
* **Repeat mode**: Send the same code multiple times in sequence, configurable repeat count, useful for system testing
* **Code validation**: Verify EAN/UPC checksums, validate format before sending, visual feedback for valid/invalid codes
* **Enhanced visual feedback**: SD card connection indicator, save operation indicator, progress bars for long operations
* **WiFi webhook support**: Connect Cardputer to WiFi, receive HTTP POST requests with codes to send, remote control via web interface or API

---

## 👤 Author

**Douglas Rubim**  
GitHub: [@douglasrubims](https://github.com/douglasrubims)

---

## 📄 License

MIT License. See [LICENSE](LICENSE) for details.


# 💊 Smart IoT Medicine Vending Machine

**ESP32 + Arduino Mega + Firebase + Web Interface**

![Status](https://img.shields.io/badge/Status-Prototype-orange)
![License](https://img.shields.io/badge/License-Non--Commercial-red)
![IoT](https://img.shields.io/badge/IoT-ESP32%20%2B%20Arduino-blue)

---

## ⚠️ LICENSE & IMPORTANT USAGE TERMS

> [!IMPORTANT]
> **READ BEFORE USING OR CLONING THIS PROJECT**

By accessing, downloading, or using this code/project, you agree to the following strict terms:

1.  **NON-COMMERCIAL ONLY**: This project is strictly for **personal, educational, or hobbyist use**. You are primarily forbidden from using this code, circuit, or design for any commercial product, mass production, or for-profit service.
2.  **NO OWNERSHIP CLAIMS**:
    *   You may **NOT** publicly claim this project as your own original work.
    *   You may **NOT** state to media, news outlets, social media platforms, or in professional portfolios that you built or designed this system entirely by yourself.
    *   You MUST provide attribution to the original creator if showcasing this project in any public forum.
3.  **AS-IS WARRANTY**: This system deals with medicine dispensing. The authors are not liable for any medical issues, incorrect dispensing, or hardware failures. Use at your own risk.

---

## 📖 Project Overview

The **Smart Medicine Vending Machine** is a fully automated IoT solution designed to dispense medicines safely and efficiently. It bridges the gap between physical hardware and digital control by using a **secure web interface** for user interaction and a **dual-microcontroller architecture** for robust hardware management.

### ✨ Key Features
*   **📱 Mobile-First Web App**: Users login via a secure web dashboard (HTML/JS) to select medicines.
*   **💳 Digital Wallet System**: Integrated logic for deducting balance upon successful dispensing.
*   **🩺 Prescription & General Modes**:
    *   **Prescribed**: Fetches a specific doctor's prescription from the database.
    *   **General**: Allows selection of Over-The-Counter (OTC) medicines.
*   **🤖 Precision Hardware**: Uses **NEMA 17 Stepper Motors** for accurate dispensing.
*   **⚡ Laser Dispense Verification**: An LDR + Laser system confirms the physical drop of the pill before marking the transaction as complete.
*   **☁️ Real-time Database**: Powered by **Google Firebase Firestore** for live stock and user data management.

---

## 🛠 Tech Stack

### Software
*   **Frontend**: HTML5, CSS3, Vanilla JavaScript.
*   **Backend / DB**: Firebase Firestore (NoSQL), Firebase Authentication (optional).
*   **Protocols**:
    *   **WebSocket**: For low-latency communication between the Web App and ESP32.
    *   **UART Serial**: For communication between ESP32 and Arduino Mega.
    *   **mDNS**: For resolving `esp32.local` hostname.

### Firmware
*   **ESP32**: Handles WiFi, WebSockets, Laser/LDR logic, and Master Control.
*   **Arduino Mega 2560**: Handles Motor driving (6 dedicated drivers) and Relay control.

---

## 🧩 Hardware Components (BOM)

| Component | Quantity | Description |
| :--- | :---: | :--- |
| **ESP32 Dev Module** | 1 | Main WiFi controller & Logic Master. |
| **Arduino Mega 2560** | 1 | Motor controller (needs many I/O pins). |
| **NEMA 17 Stepper Motor** | 6 | For dispensing mechanisms (Coils). |
| **A4988 Motor Driver** | 6 | Stepper drivers (with capacitors). |
| **Laser Diode Module** | 1 | For drop detection beam (5V/3.3V). |
| **LDR Sensor** | 1 | Light Dependent Resistor (detects beam break). |
| **Relay Module (1-Ch)** | 1 | Active Low relay for auxiliary power/light. |
| **Power Supply** | 1 | 12V 5A+ (for motors) & 5V (for microcontrollers). |
| **Breadboards/PCB** | - | For connections. |
| **Jumper Wires** | - | M-M, M-F, F-F. |

---

## 🔌 Circuit & Pinout

### 1. Inter-Board Communication (UART)
The ESP32 sends commands to the Arduino Mega.
*   **ESP32 TX (GPIO 17)** ➡️ **Arduino Mega RX1 (Pin 19)**
*   **ESP32 RX (GPIO 16)** ➡️ **Arduino Mega TX1 (Pin 18)**
*   **GND** ➡️ **GND** (Common Ground is Critical!)

### 2. ESP32 Connections
| Component | ESP32 Pin | Function |
| :--- | :--- | :--- |
| **Laser Diode** | GPIO 26 | Beam Emitter (High = On) |
| **LDR Sensor** | GPIO 34 | Analog Input (Beam detector) |
| **TX** | GPIO 17 | Serial Transmit to Mega |
| **RX** | GPIO 16 | Serial Receive from Mega |

### 3. Arduino Mega Connections (Motors)
*All motor drivers (A4988) share common Enable (optional) and Power.*

| Motor ID | STEP Pin | DIR Pin | Description |
| :---: | :---: | :---: | :--- |
| **1** | 2 | 8 | Medicine Slot 1 |
| **2** | 3 | 9 | Medicine Slot 2 |
| **3** | 4 | 10 | Medicine Slot 3 |
| **4** | 5 | 11 | Medicine Slot 4 |
| **5** | 6 | 12 | Medicine Slot 5 |
| **6** | 7 | 13 | Medicine Slot 6 |

*   **Relay Module**: Pin **22** (Active Low logic).

---

## 🚀 Step-by-Step Setup Guide

### Phase 1: Firebase Configuration
1.  Go to [Firebase Console](https://console.firebase.google.com/) and create a project.
2.  **Firestore Database**: Create a database.
    *   **Collection `patients`**:
        *   Doc ID: `<Mobile_Number>`
        *   Fields: `name` (string), `pin` (string/number), `wallet` (number), `UHID` (string).
        *   Subcollection `prescribed` -> Document `prescription` -> Field `med_num`: "1,3" (string).
    *   **Collection `medicines`**:
        *   Doc ID: `<1 to 6>` (Matches Motor ID).
        *   Fields: `name` (string), `price` (number), `stock` (number).
3.  **Web App Config**:
    *   Go to Project Settings > General > Add App (Web).
    *   Copy the `firebaseConfig` object (API Key, Project ID, etc.).

### Phase 2: Web Interface
1.  Open `web/index.html`.
2.  Find the `firebaseConfig` variable around line 241.
3.  **Replace** the placeholder values with your actual Firebase credentials copied in Phase 1.
4.  Save the file. You can open this file directly in a mobile browser (if connected to same network) or host it via VS Code Live Server / Firebase Hosting.

### Phase 3: Firmware Upload
#### ESP32
1.  Open `firmware/Esp32/Esp32.ino` in Arduino IDE.
2.  Install Libraries: `ArduinoJson` (by Benoit Blanchon), `WebSockets` (by Markus Sattler).
3.  **Edit Credentials**:
    ```cpp
    const char *ssid = "YOUR_WIFI_NAME";
    const char *password = "YOUR_WIFI_PASSWORD";
    ```
4.  Select Board: **DOIT ESP32 DEVKIT V1** (or similar).
5.  Upload. Note the IP address printed in Serial Monitor or access via `ws://esp32.local:81`.

#### Arduino Mega
1.  Open `firmware/Arduino_Mega/Arduino_Mega.ino`.
2.  Select Board: **Arduino Mega 2560**.
3.  Upload.

---

## 📱 How to Use
1.  **Power On**: Turn on the 12V power supply. The ESP32 and Mega will boot up.
2.  **Connect**: Connect your phone/laptop to the **same WiFi network**.
3.  **Open App**: Open `index.html` on your phone.
4.  **Login**: Enter the generic credentials you created in Firestore (e.g., Mobile: 1234567890, PIN: 1234).
5.  **Select Mode**:
    *   **Prescribed**: Loads medicines pre-assigned to you in Firestore.
    *   **General**: Browse all available stocks.
6.  **Dispense**: Add items -> Confirm Bill -> Watch the magic!
    *   *The motors will turn, the product will drop, breaking the laser beam, and the system will confirm success.*

---

## ❓ Troubleshooting
*   **"Details not loading"**: Check if `web/index.html` has the correct Firebase keys.
*   **"WebSocket Connection Failed"**: Ensure ESP32 is powered, on the same WiFi, and `ws://esp32.local:81` is reachable. Try using the ESP32's IP address in `index.html` line 261 if `esp32.local` fails.
*   **Motor Vibrates but doesn't turn**: Check wiring pairs on NEMA 17 or increase current on A4988 pot.
*   **Dispense loop doesn't stop**: Ensure Laser is aligned with LDR. The LDR value must be high (laser hitting it) and drop low (object blocking it). Adjust `LDR_THRESHOLD` in `Esp32.ino`.

---

## 🔐 Credits & Authorship
**Designed & Developed for Educational Purposes.**
*   Logic & Architecture: [Rahul V H]
*   Libraries Used: ArduinoJson, WebSockets, FirebaseJS.

> **Reminder**: You may not present this project as your own creation in the media. All rights reserved for the original logic structure.

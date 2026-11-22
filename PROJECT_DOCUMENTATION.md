# NARA Project Documentation - AI Learning Console (PSP Style)

## 1. Project Overview
NARA adalah ekosistem alat pembelajaran berbasis AI yang berbentuk konsol handheld (mirip PSP). Sistem ini mengintegrasikan hardware ESP32-S3 dengan server AI untuk memberikan pengalaman belajar interaktif melalui audio, visual, dan input fisik.

### System Architecture
`ESP32-S3 (Device)` $\leftrightarrow$ `HiveMQ (MQTT)` $\leftrightarrow$ `FastAPI (Server)` $\leftrightarrow$ `Groq AI / PostgreSQL / Redis`
`Website (Admin/User)` $\leftrightarrow$ `FastAPI (Server)`

---

## 2. Hardware Specification (Firmware)

### Core Module
- **MCU**: ESP32-S3 WROOM N16R8 CAM
- **Flash**: 16MB
- **PSRAM**: 8MB Octal
- **Board**: `bread-compact-wifi-s3cam`
- **Firmware**: ESP-IDF 6.x dengan LVGL di atas panel ILI9341

### Peripheral Mapping
#### A. Display (TFT SPI)
- **Driver**: ILI9341
- **Bus**: SPI3
- **Pins**: 
  - SCLK: GPIO 19
  - MOSI: GPIO 20
  - CS: GPIO 45
  - DC: GPIO 47
  - RST: GPIO 21
- **Orientation**: Landscape (320x240)

#### B. Gamepad Input (I2C Bus)
Menggunakan bus I2C pada **GPIO 3 (SDA)** dan **GPIO 38 (SCL)**. GPIO3
dipilih agar tidak berbenturan dengan SCCB kamera pada GPIO4/GPIO5.

**1. MCP23017 (Digital I/O Expander)**
- **Address**: 0x20
- **Button Layout**:
  - **D-pad**: GPA0 - GPA3 (Up, Down, Left, Right)
  - **Face buttons**: GPA4 - GPA7 (A, B, X, Y)
  - **Shoulder/system**: GPB0 - GPB5 (L1, R1, Start, Select, Home, Camera)
  - **Stick press**: GPB6 - GPB7 (L3, R3)

**2. ADS1115 (Analog Reader)**
- **Address**: 0x48
- **Joystick Mapping**:
  - **Channel A0**: Left joystick X
  - **Channel A1**: Left joystick Y
  - **Channel A2**: Right joystick X
  - **Channel A3**: Right joystick Y
  - **Joystick click**: dibaca sebagai tombol L3/R3 melalui MCP23017

#### C. Audio System (I2S)
- **Mic (INMP441)**: WS: 1, SCK: 2, SD: 42
- **Speaker (MAX98357)**: BCLK: 40, LRCLK: 41, DOUT: 39

#### D. Camera (OV2640)
- **Interface**: Parallel DVP (GPIO 4-18 range) - *Protected Zone*.

---

## 3. Software Implementation

### Firmware (ESP-IDF v6.0.1)
- **Input Manager**: `gamepad_get_state()` menyediakan 16 tombol, dua joystick,
  dan status kesiapan MCP23017/ADS1115.
- **Display Engine**: Mendukung rendering GIF wajah (SPIFFS) dan teks status.
- **Audio Pipeline**: Full-duplex I2S untuk interaksi suara dengan AI.
- **Connectivity**: WiFi $\rightarrow$ MQTT HiveMQ. Firmware aktif dikonfigurasi
  untuk broker LAN; tunnel hanya diperlukan jika perangkat berada di jaringan
  yang berbeda.

### Server (FastAPI)
- **AI Engine**: Menggunakan Groq (llama-3.1-8b-instant) dengan custom system prompt.
- **Auth**: Google OAuth 2.0.
- **Database**: PostgreSQL (Users, Materials, Questions, Device Pairing).
- **Messaging**: MQTT topic `nara/device/{id}/status` dan
  `nara/device/{id}/command` untuk heartbeat, status, dan `set_mode`.

### Website (Frontend)
- **Tech**: Static HTML/JS/CSS.
- **Features**: 
  - Dashboard Device (Status Online/Learning).
  - AI Tutor Chat.
  - Learning Module (Materi & Video YouTube).
  - Practice System (Multiple Choice, Short Answer) dengan scoring otomatis.

---

## 4. Interaction Logic (UX)

| Input | Action | Result |
| :--- | :--- | :--- |
| **Joystick** | Scroll / Move | Navigasi menu materi / kursor AI |
| **Button $\times$** | Confirm | Pilih jawaban / Masuk materi |
| **Button $\bigcirc$** | Back | Kembali ke menu / Keluar modal |
| **Button $\triangle$** | AI Hint | Meminta petunjuk jawaban dari AI |
| **Button R1** | PTT | Rekam suara $\rightarrow$ Kirim ke AI Tutor |
| **Button Start** | Home | Kembali ke Dashboard Utama |

---

## 5. Environment & Deployment
- **MQTT Broker**: HiveMQ (Docker)
- **Server Deployment**: Docker Compose (`nara-api`, `nara-postgres`, `nara-redis`, `nara-hivemq`)
- **Tunneling**: Ngrok (HTTPS for API, TCP for MQTT)
- **Firmware Build**: `idf.py build` (Target esp32s3)

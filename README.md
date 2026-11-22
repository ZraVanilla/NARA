# NARA

> **NARA — Koding dan Kecerdasan Artifisial untuk Pembelajaran Interaktif**

NARA adalah sebuah **sistem pembelajaran berbasis IoT** yang dirancang khusus untuk mendukung pembelajaran **KKA (Koding dan Kecerdasan Artifisial)**.

NARA menggabungkan **perangkat IoT, server, AI, dan website** dalam satu ekosistem pembelajaran yang interaktif.

---

## 🎯 Tujuan

NARA dirancang untuk membuat pembelajaran KKA menjadi lebih:

* Interaktif
* Praktis
* Mudah dipahami
* Adaptif terhadap tingkat pendidikan pengguna
* Terhubung antara perangkat fisik dan website
* Didukung oleh kecerdasan artifisial

---

# 🧩 Ekosistem NARA

NARA terdiri dari tiga komponen utama:

```text
┌─────────────────┐
│     WEBSITE     │
│                 │
│ Belajar         │
│ Latihan         │
│ Coding Lab      │
│ Progress        │
└────────┬────────┘
         │
         │ HTTPS / WebSocket
         ▼
┌─────────────────┐
│      SERVER     │
│                 │
│ FastAPI         │
│ PostgreSQL      │
│ Redis           │
│ HiveMQ MQTT     │
│ AI              │
└────────┬────────┘
         │
         │ MQTT
         ▼
┌─────────────────┐
│    NARA IoT     │
│                 │
│ ESP32-S3        │
│    ILI9488 LCD  │
│    OV2640 Camera│
│    Audio I2S    │
│    Gamepad I2C  │
└─────────────────┘
```

Ketiga komponen tersebut saling terhubung dan bekerja sebagai satu sistem.

---

# 🤖 NARA IoT

Perangkat utama NARA menggunakan:

* ESP32-S3 WROOM N16R8 CAM
* INMP441 Omnidirectional MEMS Microphone
* MAX98357 I2S Audio Amplifier
* ILI9488 TFT LCD 4" 480×320
* 16 tombol melalui MCP23017 dan dua joystick analog melalui ADS1115

Perangkat NARA berfungsi sebagai antarmuka fisik untuk berinteraksi dengan sistem pembelajaran.

---

# 📚 Mode Pembelajaran

NARA memiliki empat mode utama.

### 1. Voice with AI

Pengguna dapat berbicara dengan NARA menggunakan microphone.

```text
Suara
 ↓
ESP32
 ↓
STT
 ↓
NARA Server
 ↓
AI
 ↓
TTS
 ↓
ESP32
 ↓
Speaker
```

NARA dapat memberikan jawaban dalam bentuk suara.

---

### 2. Belajar

Pengguna dapat mempelajari materi KKA melalui perangkat NARA maupun website.

Materi berasal dari server dan dapat disesuaikan berdasarkan tingkat pendidikan pengguna.

Contoh materi:

* Algoritma
* Pemrograman
* HTML
* CSS
* JavaScript
* Dasar Kecerdasan Artifisial
* Logika Pemrograman
* dan materi KKA lainnya

---

### 3. Latihan

NARA menyediakan latihan soal yang dapat berasal dari:

* Database server
* Soal yang dibuat oleh AI

Tingkat kesulitan soal disesuaikan dengan tingkat pendidikan pengguna.

---

### 4. Coding Lab

Coding Lab memungkinkan pengguna membuat dan menjalankan kode melalui website.

Sistem dapat:

* Menyimpan kode
* Menjalankan kode
* Menampilkan output
* Menampilkan error
* Menganalisis kesalahan menggunakan AI
* Memberikan penjelasan
* Membantu pengguna memahami kesalahan kode

Tujuannya bukan hanya memberikan jawaban, tetapi membantu pengguna **memahami proses pemrograman**.

---

# 🎓 Tingkat Pendidikan

Materi dan latihan disesuaikan dengan tingkat pengguna.

### SD

* Kelas 4
* Kelas 5
* Kelas 6

### SMP

* Kelas 7
* Kelas 8
* Kelas 9

### SMA / SMK

* Kelas 10
* Kelas 11
* Kelas 12

Tingkat pendidikan dapat dipilih ketika perangkat pertama kali dikonfigurasi dan juga dapat diubah melalui website.

---

# 🌐 Website

Website NARA berfungsi sebagai platform pembelajaran pendamping perangkat IoT.

Pengguna dapat:

* Mengakses materi
* Membaca modul
* Mengerjakan latihan
* Melihat hasil latihan
* Melihat progress belajar
* Menggunakan Coding Lab
* Mengelola perangkat NARA
* Mengatur tingkat pendidikan
* Berinteraksi dengan AI

Website tetap menjadi bagian dari sistem, tetapi **perangkat IoT NARA menjadi salah satu fokus utama pengalaman pengguna**.

---

# 🖥️ Server

Server merupakan pusat dari seluruh sistem NARA.

Server bertanggung jawab untuk:

* Mengelola pengguna
* Mengelola perangkat
* Mengelola materi
* Mengelola soal
* Menyimpan progress
* Menghubungkan website dengan IoT
* Memproses AI
* Menangani STT dan TTS
* Menangani Coding Lab
* Menyediakan REST API
* Menyediakan WebSocket
* Menangani komunikasi MQTT

Teknologi utama:

```text
Python
FastAPI
PostgreSQL
Redis
HiveMQ MQTT
Docker
AI API
```

---

# 🌍 Arsitektur Prototype

NARA saat ini masih dalam tahap **prototype**.

Server dijalankan pada laptop developer.

Website dapat di-deploy secara publik.

Perangkat NARA dapat menggunakan jaringan Wi-Fi apa pun selama memiliki akses internet.

```text
                     INTERNET
                        │
          ┌─────────────┴─────────────┐
          │                           │
          ▼                           ▼
      WEBSITE                     NARA ESP32
      DEPLOYED                    Wi-Fi bebas
          │                           │
          │ HTTPS                     │ MQTT
          │                           │
          └─────────────┬─────────────┘
                        ▼
                      ngrok
                        │
                        ▼
                  LAPTOP DEVELOPER
                        │
                  NARA SERVER
```

Pada tahap prototype, penggunaan ngrok digunakan untuk memberikan akses publik ke server yang berjalan di laptop.

---

# 🔌 Komunikasi

NARA menggunakan beberapa metode komunikasi.

### REST API

Digunakan untuk komunikasi antara website dan server.

```text
Website → REST API → Server
```

### WebSocket

Digunakan untuk komunikasi realtime.

Contohnya:

* Status perangkat
* Perubahan mode
* Progress belajar
* Status AI
* Hasil latihan

```text
Server ↔ WebSocket ↔ Website
```

### MQTT

Digunakan untuk komunikasi antara server dan perangkat NARA.

```text
Server ↔ MQTT ↔ ESP32
```

---

# 🗄️ Database

PostgreSQL digunakan sebagai database utama NARA.

Data yang nantinya dikelola antara lain:

* User
* Device
* Materi
* Kategori materi
* Progress
* Soal
* Jawaban
* Hasil latihan
* Coding project
* Coding submission
* AI conversation
* Device events

---

# 🧠 Artificial Intelligence

AI digunakan pada beberapa bagian NARA:

```text
AI
├── Voice Assistant
├── Tutor
├── Generate Questions
├── Evaluate Answers
├── Explain Materials
├── Coding Analysis
└── Coding Assistant
```

AI tidak berjalan langsung pada ESP32.

ESP32 berkomunikasi dengan server, kemudian server berkomunikasi dengan layanan AI.

---

# 🔐 Keamanan

Beberapa prinsip keamanan yang digunakan:

* API key hanya disimpan di server
* Password disimpan dalam bentuk hash
* Device memiliki identitas dan credential
* MQTT menggunakan autentikasi
* JWT digunakan untuk autentikasi pengguna
* `.env` tidak boleh masuk repository
* Coding Lab menggunakan sandbox
* Database tidak diekspos langsung ke internet

---

# 📁 Struktur Project

Project NARA nantinya terdiri dari beberapa bagian utama:

```text
NARA/
│
├── nara-server/
│
├── nara-website/
│
├── nara-esp32/
│
└── README.md
```

Masing-masing komponen memiliki tanggung jawab yang berbeda tetapi saling terhubung melalui server.

---

# 🚧 Status Project

**Status: Prototype / Development**

Tahapan pengembangan:

* [ ] Perancangan arsitektur
* [ ] NARA Server
* [ ] Database
* [ ] Authentication
* [ ] REST API
* [ ] MQTT
* [ ] WebSocket
* [ ] AI Integration
* [ ] STT
* [ ] TTS
* [ ] Website Integration
* [ ] ESP32 Integration
* [ ] Learning Mode
* [ ] Practice Mode
* [ ] Voice with AI
* [ ] Coding Lab
* [ ] Device Pairing
* [ ] End-to-End Testing

---

# 🚀 Visi

NARA dikembangkan sebagai sebuah ekosistem pembelajaran KKA yang menggabungkan:

**IoT + Website + AI + Pembelajaran**

dengan tujuan memberikan pengalaman belajar yang lebih interaktif dan tidak hanya bergantung pada satu media.

---

## Development

Project ini masih dalam tahap pengembangan.

Arsitektur, fitur, database, API, dan perangkat keras dapat mengalami perubahan selama proses pengembangan prototype NARA.

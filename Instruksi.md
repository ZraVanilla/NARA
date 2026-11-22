# NARA

## Nalar, Algoritma, Rekayasa & Artificial Intelligence

# Rencana Pengembangan Sistem NARA

## 1. Gambaran Umum

**NARA** adalah perangkat IoT edukasi yang dikembangkan khusus untuk mendukung pembelajaran:

> **KKA — Koding dan Kecerdasan Artifisial**

NARA dirancang sebagai sebuah **ekosistem pembelajaran berbasis IoT, AI, server, dan website**.

NARA tidak hanya berfungsi sebagai perangkat untuk berinteraksi dengan AI, tetapi juga memiliki sistem pembelajaran yang mencakup:

* pembelajaran materi KKA,
* latihan soal,
* pembelajaran coding,
* analisis kode menggunakan AI,
* feedback melalui suara,
* serta sinkronisasi antara perangkat IoT, server, dan website.

NARA akan dikembangkan **dari awal menggunakan ESP-IDF**.

Jika diperlukan, project atau sistem lain hanya digunakan sebagai **referensi konsep atau pembelajaran**, bukan sebagai source code utama NARA.

REFERENSI
https://github.com/78/xiaozhi-esp32

---

# 2. Tujuan Pengembangan

Tujuan utama project ini adalah membuat sebuah perangkat fisik yang dapat menjadi **teman belajar KKA**.

NARA diharapkan mampu:

* berkomunikasi dengan pengguna menggunakan suara,
* menjawab pertanyaan menggunakan AI,
* menampilkan materi pembelajaran,
* memberikan latihan soal,
* menyesuaikan materi berdasarkan tingkat pengguna,
* membantu pengguna belajar coding,
* menganalisis kode menggunakan AI,
* memberikan feedback terhadap kesalahan coding,
* memberikan feedback melalui speaker,
* terhubung dengan website,
* terhubung dengan server,
* dan menyimpan serta melakukan sinkronisasi data pembelajaran.

---

# 3. Arsitektur Utama

NARA terdiri dari tiga komponen utama:

```text
                    ┌─────────────────────┐
                    │     NARA SERVER     │
                    │                     │
                    │ API                 │
                    │ Database            │
                    │ AI                  │
                    │ STT / TTS           │
                    │ Code Analysis       │
                    │ Materi / Soal       │
                    └──────────┬──────────┘
                               │
                 ┌─────────────┴─────────────┐
                 │                           │
        ┌────────▼────────┐         ┌────────▼────────┐
        │   NARA DEVICE   │         │   NARA WEBSITE  │
        │     ESP32-S3    │         │                 │
        │                 │         │ Learning        │
        │ Voice with AI   │         │ Exercise        │
        │ Belajar         │         │ Coding Lab      │
        │ Latihan         │         │ Progress        │
        │ Coding Lab      │         │                 │
        └─────────────────┘         └─────────────────┘
```

### Server

**Otak dari seluruh sistem.**

### Website

**Ruang belajar digital pengguna.**

### NARA IoT

**Perangkat fisik dan pusat pengalaman belajar.**

---

# 4. Pengembangan dari Nol

Karena NARA dibuat dari awal, arsitektur perangkat tidak perlu mengikuti struktur Xiaozhi.

Kita dapat menentukan sendiri:

* struktur folder,
* state machine,
* event system,
* input system,
* mode manager,
* display manager,
* audio manager,
* network manager,
* API client,
* storage manager,
* configuration manager,
* dan sistem komunikasi dengan server.

Dengan demikian, sistem dapat dibuat lebih sederhana dan benar-benar disesuaikan dengan kebutuhan NARA.

Tidak perlu menggunakan:

```text
device_state
kDeviceState
```

milik Xiaozhi.

Sebagai gantinya, NARA dapat memiliki sistem state sendiri.

Contoh awal:

```text
NARA STATE MACHINE
│
├── BOOT
├── NETWORK_CONFIG
├── USER_SETUP
├── READY
│
├── MODE_VOICE_AI
├── MODE_BELAJAR
├── MODE_LATIHAN
└── MODE_CODING_LAB
```

Struktur tersebut masih dapat dikembangkan setelah arsitektur final ditentukan.

---

# 5. Hardware NARA

Hardware yang digunakan:

## 1. ESP32-S3 WROOM N16R8 CAM

Sebagai controller utama NARA.

ESP32-S3 bertanggung jawab terhadap:

* sistem perangkat,
* input tombol,
* display,
* microphone,
* speaker,
* Wi-Fi,
* komunikasi server,
* penyimpanan konfigurasi,
* dan menjalankan state machine NARA.

---

## 2. INMP441

**Omnidirectional MEMS Microphone — I2S**

Digunakan untuk:

* input suara,
* voice interaction,
* merekam suara pengguna,
* mengirim audio untuk proses STT.

---

## 3. MAX98357

**I2S Audio Amplifier**

Digunakan untuk output audio:

* jawaban AI,
* pembacaan materi,
* feedback latihan,
* feedback Coding Lab,
* notifikasi sistem.

---

## 4. LCD TFT 2.4" ILI9341

Spesifikasi:

* 240 × 320 pixel
* SPI
* RGB
* 65K colors

Digunakan untuk:

* boot screen,
* konfigurasi jaringan,
* konfigurasi pengguna,
* menu,
* pemilihan mode,
* materi,
* soal,
* Coding Lab,
* status koneksi,
* feedback,
* dan informasi lainnya.

---

## 5. 3 Button Input

NARA menggunakan tiga tombol fisik.

Setiap tombol dapat mendukung:

* single click,
* double click,
* long press.

Fungsi tombol dapat berubah sesuai mode.

---

# 6. Sistem Mode NARA

NARA memiliki empat mode utama:

```text
MODE 1
VOICE WITH AI

MODE 2
BELAJAR

MODE 3
LATIHAN

MODE 4
CODING LAB
```

Mode dapat diganti menggunakan Button 1.

```text
MODE 1
  ↓
MODE 2
  ↓
MODE 3
  ↓
MODE 4
  ↓
MODE 1
```

Sistem mode harus dibuat sebagai bagian dari state machine NARA sendiri.

---

# 7. MODE 1 — VOICE WITH AI

Mode ini merupakan mode komunikasi suara dengan AI.

Pengguna berbicara kepada NARA.

Alur:

```text
USER
 ↓
INMP441
 ↓
ESP32-S3
 ↓
STT
 ↓
NARA SERVER
 ↓
AI
 ↓
TTS
 ↓
ESP32-S3
 ↓
MAX98357
 ↓
SPEAKER
```

NARA dapat:

* menerima pertanyaan,
* mengirim suara ke server,
* mendapatkan respons AI,
* mengubah respons menjadi suara,
* dan memutarnya melalui speaker.

Mode ini merupakan mode interaksi AI utama NARA.

---

# 8. MODE 2 — BELAJAR

Mode Belajar digunakan untuk mempelajari materi KKA.

Materi berasal dari server.

Alur:

```text
NARA
 ↓
REQUEST MATERI
 ↓
SERVER
 ↓
DATABASE
 ↓
MATERI
 ↓
NARA
 ↓
ILI9341
```

Pengguna dapat:

1. memilih kategori materi,
2. memilih materi,
3. membaca materi,
4. berpindah halaman,
5. kembali ke daftar materi.

Contoh:

```text
BELAJAR

> Algoritma
  Pemrograman Dasar
  HTML
  CSS
  JavaScript
  Kecerdasan Artifisial
```

Materi akan disesuaikan dengan tingkat pengguna.

---

# 9. MODE 3 — LATIHAN

Mode Latihan digunakan untuk mengerjakan soal KKA.

Soal dapat berasal dari:

* database server,
* AI-generated questions.

Alur:

```text
SERVER
 ↓
SOAL
 ↓
NARA
 ↓
USER
 ↓
JAWABAN
 ↓
SERVER / AI
 ↓
EVALUASI
 ↓
FEEDBACK
 ↓
NARA
```

Jenis latihan dapat meliputi:

* pilihan ganda,
* jawaban singkat,
* logika,
* algoritma,
* coding sederhana,
* pemahaman konsep,
* kecerdasan artifisial.

---

# 10. Sistem Input Jawaban

Karena NARA hanya menggunakan tiga tombol, jawaban pendek harus dapat dimasukkan menggunakan sistem input khusus.

Sistem dapat menggunakan:

### Character Input

```text
A → a → B → b → C → c → D → d → ... → z
```

Kemudian:

```text
0 → 1 → 2 → 3 → ... → 9
```

Serta simbol coding:

```text
/ . , < > = + - ( ) { } [ ] : ; _
```

Contoh:

```html
<html>
```

Sistem ini ditujukan untuk jawaban pendek.

Untuk kode atau jawaban yang lebih panjang, pengguna diarahkan menggunakan **Coding Lab pada website**.

---

# 11. MODE 4 — CODING LAB

Coding Lab merupakan salah satu fitur utama NARA.

Coding Lab memungkinkan pengguna belajar coding melalui website dengan dukungan AI dan perangkat NARA.

Pengguna menulis kode melalui website.

```text
USER
 ↓
NARA WEBSITE
 ↓
CODE EDITOR
 ↓
NARA SERVER
 ↓
CODE ANALYSIS
 ↓
AI
```

AI dapat menganalisis:

* syntax error,
* struktur kode,
* logic error,
* potensi error,
* kesesuaian kode,
* dan memberikan saran.

Hasil analisis dikirim kembali ke:

```text
SERVER
 ├── WEBSITE
 └── NARA
```

NARA dapat memberikan feedback menggunakan speaker.

Contoh:

> "Ada kesalahan pada bagian kondisi if. Coba periksa kembali operator yang digunakan."

Dengan demikian Coding Lab dapat memberikan feedback melalui dua media:

**Visual → Website**

**Audio → NARA**

---

# 12. Tingkat Pembelajaran

NARA ditujukan untuk pembelajaran KKA pada:

### SD / MI

* Kelas 5
* Kelas 6

### SMP / MTS

* Kelas 7
* Kelas 8
* Kelas 9

### SMA / SMK

* Kelas 10
* Kelas 11
* Kelas 12

Total:

**9 tingkat pembelajaran.**

Struktur materi:

```text
Jenjang
   ↓
Kelas
   ↓
Materi
   ↓
Submateri
   ↓
Soal
   ↓
Evaluasi
```

Contoh:

```text
SD
└── Kelas 4
    └── Algoritma
        ├── Materi
        └── Latihan
```

---

# 13. Konfigurasi Pengguna

Saat NARA pertama kali digunakan, pengguna melakukan konfigurasi.

Konfigurasi dilakukan ketika perangkat sedang melakukan konfigurasi jaringan.

Alur:

```text
BOOT
 ↓
NETWORK CONFIGURATION
 ↓
USER CONFIGURATION
 ↓
PILIH JENJANG
 ↓
PILIH KELAS
 ↓
SAVE
 ↓
READY
```

Contoh:

```text
Pilih Jenjang

[ SD ]
[ SMP ]
[ SMA / SMK ]
```

Kemudian:

```text
Pilih Kelas

[ 4 ]
[ 5 ]
[ 6 ]
```

Data tersebut disimpan pada perangkat dan disinkronkan dengan server.

---

# 14. Pengaturan Tingkat Melalui Website

Pengguna juga dapat mengubah tingkat pembelajaran melalui website.

Contoh:

```text
PROFIL

Jenjang : SMP
Kelas   : 8

[ Ubah Tingkat ]
```

Perubahan:

```text
WEBSITE
 ↓
SERVER
 ↓
DATABASE
 ↓
NARA
```

Dengan demikian, perangkat dan website menggunakan profil pembelajaran yang sama.

---

# 15. NARA Server

Server menjadi pusat seluruh sistem.

Server bertanggung jawab terhadap:

* API,
* database,
* pengguna,
* materi,
* soal,
* tingkat pendidikan,
* progress,
* AI,
* STT,
* TTS,
* code analysis,
* komunikasi ESP32,
* komunikasi website,
* sinkronisasi data.

Struktur konseptual:

```text
NARA SERVER
│
├── API
│
├── DATABASE
│   ├── Users
│   ├── Classes
│   ├── Materials
│   ├── Questions
│   └── Progress
│
├── AI
│   ├── AI Assistant
│   ├── Question Generator
│   └── Code Analyzer
│
├── STT
│
├── TTS
│
└── DEVICE COMMUNICATION
```

Server kemungkinan dijalankan pada laptop menggunakan Docker.

Ngrok dapat digunakan jika dibutuhkan akses dari luar jaringan.

---

# 16. NARA Website

Website merupakan bagian dari ekosistem NARA.

Website harus interaktif dan memungkinkan pengguna belajar lebih leluasa.

Namun:

> **Website bukan pengganti perangkat NARA.**

Perangkat NARA tetap menjadi pusat pengalaman belajar fisik.

Website memiliki fitur:

### Dashboard

* profil,
* kelas,
* progress,
* rekomendasi belajar.

### Belajar

* materi,
* modul,
* pembahasan,
* pencarian materi.

### Latihan

* soal,
* jawaban,
* pembahasan,
* nilai,
* progress.

### Coding Lab

* code editor,
* code execution/testing,
* error analysis,
* AI feedback,
* komunikasi dengan NARA.

### Profil

* jenjang,
* kelas,
* pengaturan,
* progress.

---

# 17. Sistem Tombol

Tiga tombol digunakan sebagai input utama.

## Button 1

Khusus untuk:

> **Ganti Mode**

```text
Mode 1
 ↓
Mode 2
 ↓
Mode 3
 ↓
Mode 4
 ↓
Mode 1
```

## Button 2 & Button 3

Fungsinya menyesuaikan mode.

Konsep awal:

| Tombol   | Single Click | Double Click      | Long Press   |
| -------- | ------------ | ----------------- | ------------ |
| Button 1 | Ganti Mode   | —                 | —            |
| Button 2 | Fungsi utama | Fungsi alternatif | Back         |
| Button 3 | Fungsi utama | Fungsi alternatif | Confirm/Menu |

Mapping tersebut belum final dan dapat disesuaikan setelah desain UI/UX setiap mode dibuat.

---

# 18. State Machine NARA

Karena NARA dibuat dari awal, kita dapat membuat state machine sendiri.

Contoh:

```text
NARA STATE MACHINE
│
├── BOOT
│
├── NETWORK_CONFIG
│
├── USER_SETUP
│
├── READY
│
├── MODE_VOICE_AI
│
├── MODE_BELAJAR
│
├── MODE_LATIHAN
│
└── MODE_CODING_LAB
```

Setiap mode dapat memiliki state internal.

Contoh:

```text
MODE_BELAJAR
│
├── SELECT_MATERIAL
├── LOAD_MATERIAL
├── READING
├── NEXT_PAGE
├── PREVIOUS_PAGE
└── EXIT
```

Contoh:

```text
MODE_LATIHAN
│
├── LOAD_QUESTION
├── DISPLAY_QUESTION
├── INPUT_ANSWER
├── SUBMIT
├── EVALUATE
└── SHOW_RESULT
```

Contoh:

```text
MODE_CODING_LAB
│
├── CONNECT
├── WAITING
├── CODE_SUBMITTED
├── ANALYZING
├── SHOW_FEEDBACK
└── EXIT
```

Arsitektur final state machine akan ditentukan sebelum implementasi.

---

# 19. Struktur Project ESP-IDF

Karena dibuat dari awal, struktur project dapat dirancang secara modular.

Contoh:

```text
nara-esp32/
│
├── CMakeLists.txt
├── sdkconfig
│
├── main/
│   ├── main.cpp
│   │
│   ├── core/
│   │   ├── nara_app.cpp
│   │   ├── state_machine.cpp
│   │   ├── mode_manager.cpp
│   │   └── event_manager.cpp
│   │
│   ├── hardware/
│   │   ├── display.cpp
│   │   ├── microphone.cpp
│   │   ├── audio.cpp
│   │   └── buttons.cpp
│   │
│   ├── modes/
│   │   ├── voice_ai.cpp
│   │   ├── belajar.cpp
│   │   ├── latihan.cpp
│   │   └── coding_lab.cpp
│   │
│   ├── network/
│   │   ├── wifi_manager.cpp
│   │   ├── api_client.cpp
│   │   └── websocket_client.cpp
│   │
│   ├── storage/
│   │   └── preferences.cpp
│   │
│   └── ui/
│       ├── menu.cpp
│       ├── screens.cpp
│       └── components.cpp
│
└── components/
```

Ini merupakan **struktur awal konseptual**, bukan struktur final yang harus langsung dibuat.

Struktur final ditentukan setelah seluruh kebutuhan hardware, network, dan software dipetakan.

---

# 20. Prinsip Komunikasi

Komunikasi utama:

```text
NARA ESP32
     ↕
   Wi-Fi
     ↕
NARA SERVER
     ↕
  Internet/API
     ↕
NARA WEBSITE
```

ESP32 tidak perlu menyimpan seluruh database materi.

Server menjadi pusat data.

ESP32 mengambil data yang diperlukan sesuai konteks.

---

# 21. Prinsip Penyimpanan

ESP32 menyimpan data yang bersifat lokal seperti:

* konfigurasi Wi-Fi,
* ID perangkat,
* konfigurasi pengguna,
* kelas pengguna,
* konfigurasi dasar,
* cache yang diperlukan.

Server menyimpan data utama:

* user,
* materi,
* soal,
* progress,
* hasil latihan,
* data Coding Lab,
* dan konfigurasi pembelajaran.

---

# 22. Tahapan Pengembangan

## Tahap 1 — Perancangan Arsitektur

Tentukan:

* struktur project,
* state machine,
* event system,
* mode manager,
* hardware abstraction,
* network architecture.

---

## Tahap 2 — Hardware Foundation

Implementasikan dan uji satu per satu:

```text
ESP32-S3
 ↓
ILI9341
 ↓
3 Button
 ↓
INMP441
 ↓
MAX98357
 ↓
Wi-Fi
```

Setiap hardware harus diuji secara terpisah sebelum digabungkan.

---

## Tahap 3 — Core System

Buat:

* boot system,
* state machine,
* event manager,
* mode manager,
* configuration system.

---

## Tahap 4 — Network

Buat:

* Wi-Fi manager,
* API client,
* komunikasi server,
* device authentication,
* sinkronisasi.

---

## Tahap 5 — Voice with AI

Implementasikan:

```text
MIC
 ↓
STT
 ↓
SERVER
 ↓
AI
 ↓
TTS
 ↓
SPEAKER
```

---

## Tahap 6 — Belajar

Implementasikan:

* pemilihan materi,
* request materi,
* pagination,
* display,
* navigasi.

---

## Tahap 7 — Latihan

Implementasikan:

* request soal,
* input,
* submit,
* evaluasi,
* feedback.

---

## Tahap 8 — Website

Implementasikan:

* login/profil,
* dashboard,
* belajar,
* latihan,
* progress.

---

## Tahap 9 — Coding Lab

Implementasikan:

* code editor,
* code submission,
* code analysis,
* AI feedback,
* komunikasi dengan NARA.

---

## Tahap 10 — Integrasi

Gabungkan:

```text
NARA ESP32
      ↕
NARA SERVER
      ↕
NARA WEBSITE
```

Kemudian lakukan pengujian end-to-end.

---

# 23. Prinsip Pengembangan

Project harus dikembangkan secara bertahap.

Jangan membuat seluruh sistem sekaligus.

Gunakan pola:

```text
DESIGN
 ↓
IMPLEMENT
 ↓
BUILD
 ↓
TEST
 ↓
DEBUG
 ↓
DOCUMENT
 ↓
NEXT FEATURE
```

Setiap fitur harus dapat diuji secara independen.

Contohnya:

```text
Test Display
      ↓
Test Button
      ↓
Test Microphone
      ↓
Test Speaker
      ↓
Test Wi-Fi
      ↓
Test Server
      ↓
Test AI
      ↓
Test Mode
```

Dengan demikian, jika terjadi error, sumber masalah dapat diketahui dengan lebih mudah.

---

# 24. Project Lama sebagai Referensi

Project Xiaozhi dan server lama **tidak menjadi dasar pengembangan NARA**.

Jika digunakan, fungsinya hanya sebagai:

* referensi komunikasi IoT,
* referensi implementasi ESP-IDF,
* referensi audio,
* referensi STT/TTS,
* referensi AI,
* atau referensi arsitektur tertentu.

NARA harus memiliki:

> **arsitektur, state machine, event system, dan source code sendiri.**

Tidak perlu memaksakan konsep seperti `device_state` atau `kDeviceState` apabila konsep tersebut tidak dibutuhkan dalam desain NARA.

---

# 25. Target Akhir

Target akhir NARA adalah sebuah ekosistem:

```text
                       NARA
                        │
        ┌───────────────┼───────────────┐
        │               │               │
       IoT            Server          Website
        │               │               │
        │               │               │
     ESP32-S3        AI / API        Learning
        │            Database         Exercise
        │            STT/TTS          Coding Lab
        │            Materials        Progress
        │            Questions
        │
   ┌────┼────┬─────────────┐
   │    │    │             │
 Voice Belajar Latihan  Coding Lab
   │
   └──────── AI ────────────┘
```

NARA diharapkan menjadi:

> **Perangkat pembelajaran KKA berbasis IoT dan AI yang menghubungkan perangkat fisik, server, dan website dalam satu ekosistem pembelajaran interaktif.**

Fokus utama NARA adalah:

**Koding + Kecerdasan Artifisial + IoT + AI + Pembelajaran Interaktif.**

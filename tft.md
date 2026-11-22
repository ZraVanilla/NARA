Buat desain UI untuk perangkat IoT edukasi bernama **NARA**, sebuah alat belajar AI untuk siswa sd, smp, sma dan smk.

## TUJUAN DESAIN

Buat sebuah **UI dashboard untuk layar TFT 4.0 Inch berukuran tepat 480×320 px, landscape (ILI9488)**.

UI harus terlihat seperti versi mini dari website NARA dengan gaya **Soft Playful EdTech**: modern, bersih, ramah siswa, playful, tetapi tetap profesional dan mudah dibaca pada layar konsol.

**PENTING:**

- Jangan membuat desain seperti website desktop.
- Jangan menggunakan sidebar.
- Jangan menggunakan navbar besar.
- Jangan menggunakan scroll yang rumit.
- Semua informasi utama harus terlihat dalam satu layar.
- UI harus realistis untuk diimplementasikan menggunakan **LVGL 9**.
- Navigasi dilakukan menggunakan gamepad (D-Pad / Joystick analog + tombol aksi).
- Setiap elemen interaktif harus memiliki state **focused/selected** yang sangat jelas.

## UKURAN CANVAS

- Exact resolution: **480 × 320 px** (4.0 Inch ILI9488)
- Landscape orientation
- Safe margin: 12–16 px
- Header maksimal 48 px
- Minimum button/card size sekitar 80×80 px
- Minimum spacing antar elemen: 10–12 px
- Prioritaskan keterbacaan dan ketajaman teks/kartu.

---

# VISUAL STYLE

Gunakan gaya:

**Soft Playful EdTech**

Inspirasi visual:

- modern educational app
- playful learning interface
- friendly children's education technology
- clean rounded cards
- soft UI
- minimal kawaii-inspired interface
- polished modern dashboard
- subtle gamification
- approachable but not childish

Hindari:

- Neo-Brutalism
- terlalu banyak outline hitam
- gradient berlebihan
- glassmorphism
- cyberpunk
- dark futuristic UI
- terlalu banyak dekorasi
- UI yang terlihat seperti smartphone
- UI desktop yang diperkecil

## COLOR PALETTE

Gunakan warna utama:

- Blue: **#4D8DFF**
- Pink: **#FF4F9A**
- Purple: **#8D70F8**
- Mint: **#28B98B**
- Yellow: **#F6B93B**
- White: **#FFFFFF**
- Soft gray background: **#F6F7FB**
- Dark text: **#202333**

Gunakan warna secara terkontrol.

Background dominan putih/soft gray.

Blue dan purple digunakan untuk primary actions.

Pink digunakan terutama untuk **focused/selected state**.

Mint digunakan untuk status sukses/connected.

Yellow digunakan sebagai accent/gamification.

---

# TYPOGRAPHY

Gunakan font sans-serif rounded yang mirip:

- Plus Jakarta Sans
- Nunito
- Roboto Rounded
- Inter Rounded

Karena layar hanya 320×240:

- gunakan heading yang besar dan jelas
- gunakan body text pendek
- hindari paragraph panjang
- jangan menggunakan font tipis
- gunakan medium/bold untuk informasi penting

---

# COMPONENT STYLE

Semua card dan button menggunakan:

- rounded corners 12–18 px
- soft subtle shadow
- clean flat colors
- simple line/icon illustrations
- consistent padding
- clear hierarchy

Jangan membuat shadow terlalu kuat.

Fokus selection harus sangat terlihat.

Contoh focused card:

**normal**

- white background
- subtle border
- soft shadow

**focused**

- pink border 3 px
- slightly larger/raised appearance
- subtle pink accent
- optional small glow/soft shadow
- tetap terlihat clean

---

# SCREEN 1 — HOME / MODE SELECT

Buat halaman utama NARA.

Layout:

HEADER:

- kiri: logo/icon NARA
- tengah/kiri: teks kecil "NARA"
- kanan: WiFi/status icon

CONTENT:

Tampilkan 4 mode dalam grid **2×2**.

Card:

1. **BELAJAR**\
   icon buku\
   warna blue

2. **LATIHAN**\
   icon puzzle/quiz\
   warna purple

3. **VOICE**\
   icon microphone\
   warna pink

4. **SETTING**\
   icon gear\
   warna mint

Setiap card minimal sekitar 140×70 px.

Gunakan label yang sangat jelas.

Contoh:

┌────────────────────────────────┐\
│ NARA                     ● WiFi│\
│                                │\
│ ┌─────────────┐ ┌─────────────┐│\
│ │ 📖          │ │ 🧩          ││\
│ │ BELAJAR     │ │ LATIHAN     ││\
│ └─────────────┘ └─────────────┘│\
│                                │\
│ ┌─────────────┐ ┌─────────────┐│\
│ │ 🎤          │ │ ⚙           ││\
│ │ VOICE       │ │ SETTING     ││\
│ └─────────────┘ └─────────────┘│\
│                                │\
└────────────────────────────────┘

Navigasi:

- KIRI = pindah fokus ke kiri
- KANAN = pindah fokus ke kanan
- OK = memilih mode

Focused card harus menggunakan **pink outline tebal**.

---

# SCREEN 2 — BELAJAR

Buat halaman pembelajaran.

HEADER:

- tombol/icon back di kiri
- judul "BELAJAR"
- progress kecil di kanan

CONTENT:

Buat satu learning card besar.

Contoh:

┌────────────────────────────────┐\
│ ‹  BELAJAR                 2/5 │\
│                                │\
│ ┌────────────────────────────┐ │\
│ │       STRUKTUR HTML        │ │\
│ │                            │ │\
│ │  HTML digunakan untuk      │ │\
│ │  membuat struktur dasar    │ │\
│ │  sebuah halaman web.       │ │\
│ │                            │ │\
│ │       \<html>               │ │\
│ │       \<body>               │ │\
│ └────────────────────────────┘ │\
│                                │\
│      ← KIRI       KANAN →      │\
└────────────────────────────────┘

Bisa menampilkan:

- judul materi
- ilustrasi sederhana
- kode pendek
- ringkasan materi
- progress halaman

Navigasi:

- KIRI = halaman sebelumnya
- KANAN = halaman berikutnya
- OK = kembali / konfirmasi

---

# SCREEN 3 — LATIHAN

Buat interface quiz pilihan ganda.

HEADER:\
"LATIHAN"\
progress: "3/10"

CONTENT:

Question card di bagian atas:

"Tag HTML untuk membuat\
paragraf adalah?"

Di bawahnya 4 pilihan dalam grid 2×2:

┌───────────┐ ┌───────────┐\
│ A. \<div>  │ │ B. \<p>    │\
└───────────┘ └───────────┘

┌───────────┐ ┌───────────┐\
│ C. \<h1>   │ │ D. \<br>   │\
└───────────┘ └───────────┘

Focused option:

- pink border
- slightly raised
- clear focus indicator

Setelah OK:\
Jika benar:

- mint success indicator
- icon check
- "BENAR!"

Jika salah:

- pink/red accent
- icon X
- "COBA LAGI"

Setelah semua soal:\
buat result screen:

"SELESAI!"

"Skor kamu"

**8 / 10**

"Hebat! Terus belajar!"

Button:\
**ULANGI**\
**KEMBALI**

---

# SCREEN 4 — VOICE

Buat UI voice assistant yang terasa hidup tetapi tetap sederhana.

HEADER:\
← VOICE

CENTER:

microphone icon besar

Status:

**"Sedang mendengar..."**

Di bawah microphone tampilkan animasi waveform:

▂ ▅ ▃ ▇ ▄ ▆ ▂ ▅ ▃

Gunakan beberapa vertical bars dengan tinggi berbeda.

Tambahkan status:

● MIC AKTIF

Setelah AI menjawab:

USER:\
"Bagaimana cara membuat loop?"

AI:\
"Loop digunakan untuk menjalankan kode secara berulang."

Tampilkan jawaban dalam rounded speech card.

Button:

**ULANGI**

Focused state menggunakan pink border.

Animasi yang disarankan:

- waveform naik turun
- microphone sedikit scale/pulse
- subtle fade
- tidak menggunakan animasi berlebihan

---

# SCREEN 5 — SETTING / PAIRING

Buat halaman pengaturan perangkat.

HEADER:

← SETTING

CONTENT:

Card pairing:

"PAIR DEVICE"

**482 731**

Gunakan angka sangat besar dan mudah dibaca.

Di bawahnya:

● WiFi CONNECTED

● MQTT CONNECTED

DEVICE:\
NARA-001

IP:\
192.168.1.20

VERSION:\
v1.0.0

Button:

**PAIRING BARU**

Semua informasi harus ringkas.

Gunakan warna:

- mint = connected
- pink = action/focus
- gray = secondary information

---

# SCREEN 6 — SPLASH / LOADING

Buat splash screen minimal.

Background putih/soft gray.

Center:

NARA logo

di bawah:

**NARA**

"AI Learning Companion"

Loading indicator:

● ● ●

atau rounded progress bar kecil.

Desain harus terasa modern dan playful.

Animasi:

1. logo fade in
2. logo sedikit scale dari 95% → 100%
3. text fade in
4. loading dots bergerak
5. transisi ke Home

Durasi sekitar 1–2 detik.

---

# NAVIGATION SYSTEM

Karena perangkat hanya memiliki 3 tombol:

**KIRI**

- previous item
- previous option
- previous page

**OK**

- select
- confirm
- enter mode

**KANAN**

- next item
- next option
- next page

Pastikan setiap screen memiliki focus indicator.

Contoh focus:

NORMAL:\
white card + subtle shadow

FOCUSED:\
pink 3 px border

- slightly raised card
- subtle pink accent

Selected:\
pink/blue filled state sesuai konteks.

---

# LVGL IMPLEMENTATION CONSTRAINTS

Desain harus memungkinkan implementasi menggunakan:

- LVGL 9
- lv\_obj
- lv\_button
- lv\_label
- lv\_image
- lv\_style
- lv\_anim
- lv\_timer
- LVGL flex/grid layout

Gunakan komponen sederhana.

Hindari desain yang membutuhkan:

- complex shader
- heavy transparency
- blur
- large animated assets
- complex 3D graphics
- video
- particle system

UI harus ringan dan cocok untuk ESP32-S3.

---

# ANIMATION STYLE

Gunakan animasi yang ringan:

HOME:

- focused card scale 1.00 → 1.03
- subtle slide/fade ketika berpindah screen

BELAJAR:

- page transition horizontal slide
- duration 150–250 ms

LATIHAN:

- option focus scale sedikit
- correct answer menggunakan pop animation
- score menggunakan simple count-up

VOICE:

- microphone pulse
- waveform bars bergerak
- subtle breathing animation

SPLASH:

- logo fade + scale
- loading dots sequential animation

Semua animasi harus cepat, smooth, dan tidak mengganggu usability.

---

# OUTPUT VISUAL

Tampilkan **6 screen UI dalam satu design sheet**, masing-masing diberi label:

1. HOME
2. BELAJAR
3. LATIHAN
4. VOICE
5. SETTING
6. SPLASH

Setiap screen harus ditampilkan sebagai **320×240 landscape UI mockup**.

Gunakan pixel-perfect layout.

Tampilkan juga beberapa contoh state:

- Normal
- Focused
- Selected
- Success
- Error

Desain harus terlihat seperti **produk IoT edukasi sungguhan**, bukan sekadar wireframe.

Prioritas utama:

**READABILITY → NAVIGATION → CONSISTENCY → PLAYFULNESS → DECORATION**

Hasil akhir harus clean, cute, modern, compact, dan realistis untuk diimplementasikan pada TFT 320×240 menggunakan LVGL 9.

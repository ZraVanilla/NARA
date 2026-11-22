# NARA — Project Memory & Environment

## Goal
Bangun & selesaikan ekosistem NARA: firmware ESP32-S3 (board `bread-compact-wifi-s3cam`), server FastAPI, dan website agar saling terhubung; perbaiki error server & auth (login Google).

## Environment
- Bahasa komunikasi: Indonesian.
- Shell: PowerShell 5.1 (pakai `;` + `if ($?)`; PowerShell memotong tanda kutip ganda ke curl → selalu pakai `--data-binary "@file.json"`).
- ESP-IDF v6.0.1 terinstal & build LOKAL JALAN: `D:\.espressif\v6.0.1\esp-idf`, toolchain `C:\Users\User\.espressif\tools\xtensa-esp-elf\esp-15.2.0_20251204`, Python env `idf6.0_py3.11_env`. Aktifkan via `. "D:\.espressif\v6.0.1\esp-idf\export.ps1"` lalu `idf.py build` (target esp32s3). Build dir lama bisa terkunci proses python lain → kill dulu.
- Board ESP32-S3 WROOM N16R8 CAM: pinout identik Xiaozhi `bread-compact-wifi-s3cam` (`C:\Users\User\Desktop\xiaozhi-esp32\main\boards\bread-compact-wifi-s3cam\config.h`). GPS/FATFS tambahan memang diperbolehkan sebagai ekstensi.
- `.env` server (aktual): `AI_PROVIDER=gemini`, `AI_API_KEY=AQ.Ab8RN6Jw...` (mendukung multi-key dipisah koma untuk auto-failover & rotasi akun gratisan), `AI_BASE_URL=https://generativelanguage.googleapis.com/v1beta/openai`, `AI_MODEL=gemini-3.5-flash-lite`, `AI_VISION_MODEL=gemini-3.5-flash-lite`, fallback Groq & OpenRouter; `PUBLIC_API_URL`/`WEBSITE_URL=https://a0e0-140-213-200-210.ngrok-free.app`, `JWT_SECRET=nara-dev-jwt-secret-change-in-production`; `GOOGLE_CLIENT_ID=353734360250-oldg0l720jhn12344ojfq4svtd3ctrec.apps.googleusercontent.com`. Multimodal Vision aktif (kamera ESP32-S3 & upload foto), STT native Gemini/Whisper, TTS Multi-Voice Selector (ElevenLabs `adam`/`bella`/`antoni` dengan multi-key pool, Gemini Native `kore`/`aoede`/`puck`/`charon`, Edge Neural `gadis`/`ardi` PCM WAV 16kHz & MP3) via `GET /api/v1/ai/voices`.
- MQTT broker = **HiveMQ via Docker** (`nara-hivemq`, port 1883+8080; Control Center login `admin`/`hivemq`), anonymous (tanpa auth). `.env`: `MQTT_HOST=hivemq`, `MQTT_PORT=1883`, `MQTT_TLS=false`, username/password kosong.
- Docker Compose: `nara-api`, `nara-postgres` (users path16), `nara-redis`, `nara-hivemq` (ganti dari mosquitto). Api di-mount `./app` read-only + `--reload`.
- **Device akses broker via ngrok TCP tunnel** `nara-mqtt`: `tcp://0.tcp.ap.ngrok.io:14555` → `localhost:1883` (karena WiFi laptop & ESP32 beda jaringan). URL berubah tiap ngrok restart → sinkronkan ke `NARA_MQTT_URI` firmware. Tunnel lain: `nara-api` (https 8000), `nara-ws` (tcp 9001).
- Frontend bisa jalan dari `file://` (origin `null`) — CORS menyertakan `"null"`, `allow_credentials=False`.

## Architecture rules
- Tiru arsitektur Xiaozhi (provisioning, audio pipeline, state machine), tapi server/protokol/MQTT topic/DB/website adalah milik NARA sendiri — JANGAN pakai server Xiaozhi.
- MQTT topics: `nara/device/{id}/status`, `nara/device/{id}/command`.
- Firmware reset ke mode Provisioning jika NVS tidak punya config; publish status `nara/device/{id}/status` retained, subscribe command, heartbeat 30s, dukungan `set_mode`.

## Work state
### Done (server)
- Health pakai `session.execute(text("SELECT 1"))`; callback Paho v2 `_on_connect`/`_on_disconnect`; handler MQTT via `asyncio.run_coroutine_threadsafe` + `_schedule_handler`; `command_id` dalam publish; validasi `DeviceStatus`; auto-register device baru saat status masuk; token device divalidasi untuk event MQTT.
- Google auth: setting `GOOGLE_CLIENT_ID`, `google-auth==2.37.0`, `POST /api/v1/auth/google`, `GET /api/v1/auth/google/config`, `GoogleLoginRequest`. Krusial: `UserResponse.model_config={"from_attributes":True}` (fix register 500).
- CORS: `allow_origins` = `CORS_ORIGINS` + `"null"`, `allow_credentials=False`.
- Fix server crash startup: tambah dependency `requests==2.32.3` (dibutuhkan `google.auth.transport.requests`).
- Auth smoke test lulus: register 201 (row users id15 STUDENT), login password salah 401, login akun tidak dikenal 401, login benar → token, `/auth/me` valid 200, token invalid 401, `/auth/google/config` 200 `{"client_id":""}`.

### Done (website)
- `init()` async validasi sesi via `/auth/me` sebelum `showApp()`; `_fetch` tangkap network error "Server tidak dapat dihubungi..."; login divalidasi `access_token`+`user`; register → pesan "Akun berhasil dibuat, silakan login" (login ulang, bukan auto-masuk); Google GSI (script, tombol, `googleLogin`, polling render); `window.NARA_API_BASE` override. `node --check` pass.

### Done (hardware & input)
- Migration from TJC display to 4-inch TFT SPI (ILI9341).
- Integrated MCP23017 I/O Expander for 13 digital buttons (L1-L4, M1-M3, R1-R4, T1-T2).
- Integrated ADS1115 for high-precision joystick reading (X, Y, Click).
- Pinout Fix: Moved I2C SDA to GPIO 3 to avoid collision with Camera D3 (GPIO 14).
- Optimized PSRAM: Removed GIF animations to ensure maximum stability and memory for audio/display.
- Voice Pipeline: Designed streaming architecture (STT $\rightarrow$ Groq $\rightarrow$ TTS) for instant response.


### Done (end-to-end browser, Playwright)
- Static site di `http://localhost:5500` (Python `http.server`), API `http://localhost:8000`. Chromium headless via `C:\Users\User\AppData\Local\Python\pythoncore-3.14-64\python.exe` (playwright 1.62 terinstal di Py3.14, BUKAN di `python` default yang hermes venv).
- Alur auth lulus: register 201 → pesan "Akun berhasil dibuat. Silakan login..." → login salah 401 tetap di auth screen → login benar → dashboard → navigasi semua view → logout. No console error.
- Fix di website: pesan sukses register dipindah ke `#login-error` (sebelumnya di `#reg-error` yang form-nya disembunyikan); `getMaterials` pakai `/materials` tanpa trailing slash (trailing slash bikin 307 redirect tanpa header CORS → browser block); `getProfile` pakai `GET /auth/me` (sebelumnya `/users/me` yang hanya admin → 403).
- Fix di server: `MaterialItem`/`UserDetail`/`QuestionItem`/`SessionListItem` diberi `model_config={"from_attributes":True}` (tiga 500 muncul di E2E); `_generate_questions` di practice match `education_level` prefix (`SMA` cocok `SMA-10`, dst).
- Latihan E2E lulus: render soal true_false/short_answer/multiple_choice, submit, skor tampil (17.6%). Fix frontend: soal tanpa `options` (true_false/short_answer) sekarang punya UI jawaban.
- Dukungan device E2E: publish MQTT status `nara/device/NARA-E2E/status` retained → auto-register id2 ONLINE/LEARNING; UI dashboard+device view menunjuk device & mode; kirim command `set_mode` lewat UI → record `status=sent` → terpublish ke `nara/device/NARA-E2E/command` dengan `command_id`.
- Seed questions berhasil: remap `material_id` 1-6 → id nyata (26/28/30/25) di `app/practice/seed_questions.json`, 17 soal masuk (sebelumnya 0). Catatan: `seeds/seed_questions.py` punya bug `conn.execute` tanpa `await` (diperbaiki), dan mount `./app` read-only → seed via /tmp script.
- Data bersih: user uji `e2e*@example.com` dihapus; `smoke-auth@example.com` (id15) & device `NARA-TEST`,`NARA-E2E` dipertahankan.

### Open / next
- Test via tunnel ngrok (`https://a0e0-140-213-200-210.ngrok-free.app`) sebagai origin — GSI Google TIDAK diizinkan dari origin `localhost:5500` (error console "origin is not allowed"), harus diuji dari tunnel → login Google hanya berfungsi via URL ngrok.
- Flash firmware ke board (device ID `NARA-001`), verifikasi: LCD landscape, MQTT connect ke HiveMQ via tunnel, status online tampil di dashboard, command `set_mode` diterima.
- Catatan: WiFi config diambil dari NVS (bukan makro header) — provisioning via hotspot `NARA-WIFI`; kalau NVS sudah terisi, flash langsung connect.
- Jangan lupa provider URL = `http://localhost:8000`; website statis hidup di `http://localhost:5500` (Python http.server; gunakan Py3.14 untuk playwright).

### Done (perbaikan 4 fitur, 2026-08-11)
- Belajar: buka materi sekarang memakai modal `#material-modal` + `api.getMaterial(id)` → tampilkan `content` (escape + pre-wrap). CSS modal ditambahkan.
- Device: `list_devices` (devices/router.py) hanya mengembalikan device dengan pairing aktif milik user saat ini (JOIN DevicePairing). Semua device dummy (`NARA-E2E`, `NARA-TEST`) dihapus dari DB → web menampilkan "Tidak terhubung" bila akun belum men-pair device nyata.
- AI Tutor: `NARA_SYSTEM_PROMPT` (ai/provider.py) diubah — jawaban pendek (3-4 kalimat), tanpa markdown/**/#, bahasa santai friendly; `max_tokens` 512. Tampilan chat render pakai `escapeHtml` + `<br>` (renderTutorText). Teruji jawaban tanpa `**`.
- Latihan: seed_questions.json diperluas → 40 soal untuk semua level (SD-5/6, SMP-7/8/9, SMA-10/11/12, SMK-10/12). User Google tanpa level (kosong) → frontend fallback `SD` yang kini punya 6+6 soal. Prefix-match education_level sudah benar.

### Done (latihan & pembahasan + video, 2026-08-12)
- Alur latihan revert feedback per-soal: `submitAnswer` simpan jawaban saja; hasil akhir tampil skor + "Pembahasan Jawaban yang Salah" (kartu per soal: teks, jawabanmu dicoret, jawaban benar, penjelasan) atau "Semua jawaban benar!". `formatAnswerText` (A. teks / Benar-Salah / drag_word) & `renderExplanation` (embed YouTube).
- Fix scoring MC: jawaban dikirim sebagai huruf kunci (A/B/C/D) bukan teks pilihan → skor 0% → 90%.
- Video YouTube di pembahasan: server `app/ai/youtube.py` + endpoint `GET /api/v1/ai/youtube/search?q=&level=`; frontend `api.searchYouTube` + `loadPembahasanVideos` (iframe per kartu salah). Teruji 10/10 video.
- User uji latihan dibersihkan dari DB.

### Done (broker HiveMQ + firmware MQTT, 2026-08-12)
- Pindah broker: mosquitto → HiveMQ docker (compose `nara-hivemq`), anonymous. Server connect `hivemq:1883` (log "MQTT connected to broker"). Device lewat ngrok tunnel `mqtt://0.tcp.ap.ngrok.io:14555` (CONNACK 0x00 diterima). EMQX Cloud (p452d221, TLS) sempat dipasang lalu ditinggalkan.
- `app/mqtt/client.py` + config: dukungan `MQTT_TLS` (bool) — tetap relevan kalau balik ke broker TLS.
- Firmware `NARA_MQTT_URI=mqtt://0.tcp.ap.ngrok.io:14555`, tanpa auth.

### Done (animasi wajah GIF di firmware, 2026-08-12)
- `sdkconfig.defaults` baru (persisten): flash 16MB, PSRAM octal 80MHz + USE_MALLOC, partition table custom `partitions.csv` (nvs, phy_init, factory app 4MB @0x10000, storage SPIFFS 0xBF0000 @0x410000). Fix: `idf.py set-target` menimpa edit manual sdkconfig.
- `storage_data/` berisi 37 GIF "Emoji Dasai Mochi" dikompres ffmpeg → 240x146 @12fps (~7.7MB, storage.bin 12MB). Sumber: `D:\Downloads\emoji dasai to xiaozhi`.
- `gifdec.c/.h` standalone (tanpa LVGL) di `main/`, port dari Xiaozhi; tambah forward decl `gif_open` (fix compile error).
- `face_display.c/.h`: mount SPIFFS `/storage`, task render GIF per mode (`vuive`→voice_with_ai, `suynghi`→learning, `ngau`→practice, `ngongan`→coding_lab, fallback `boiroi`); `nara_face_start/show/hide/request_mode`.
- `hardware.c`: mutex LCD (`lcd_lock`) di semua fungsi display publik — FIX crash `LoadProhibited` (race SPI LCD antara face task & handler event MQTT yang memanggil `nara_face_show` → `nara_display_fill`). Mirror akhir: `swap_xy(true)` + `mirror(false,false)`.
- Flash berhasil (COM4): bootloader + partition table + app + storage.bin. Verifikasi serial: SPIFFS mounted, `vuive.gif` 75KB ter-decode, WiFi connect (Zra linux), MQTT connected, heartbeat jalan.
- Server/DB: device `NARA-000001` ONLINE `VOICE_WITH_AI` heartbeating 30s.
- Open: cek visual LCD (orientasi teks, animasi GIF); test command `set_mode` via web/MQTT → GIF ganti; sinkronkan URL tunnel ngrok ke `NARA_MQTT_URI`.

### Done (NARA Desktop Companion — Electron, 2026-10-07)
- Riset referensi: `Taby-mac-arm64.dmg` (macOS Apple Silicon, Electron 1.0.13, `com.heytaby.desktop`, SIA TRIIIS/heytaby.com) — AI companion lokal + device fisik (BLE/USB), MCP server port 43127, Kokoro TTS + Parakeet STT. Bedah via ekstraksi UDIF blkx → HFS+ → `app.asar`.
- Bikin app baru `nara-desktop/` (Electron + React + TS, electron-vite). MVP: login/register JWT, dashboard progres, belajar (materi), AI Tutor (chat + `/ai/tts`), perangkat (list + `set_mode` via server & broker MQTT), wajah pendamping (jendela "notch" transparan), tray, WS live `/ws`.
- Struktur: `src/main` (lifecycle/tray/IPC, `windows.ts`, `store.ts`, `device-bridge.ts` MQTT), `src/preload` (`window.nara`), `src/renderer` (React + `notch.html`), `src/shared` (tipe). Server tetap sumber utama; MQTT bridge opsional untuk kontrol langsung.
- Build & typecheck lulus di Linux: `npm run dev:linux` (butuh `--no-sandbox` di mesin ini), `npm run build`, `npm run typecheck`. Electron boot sehat (terverifikasi alive, log bersih).
- Open/next: MCP server NARA (tools device/materials/practice/ai) → TTS/STT lokal (Kokoro/whisper) di app → sinkron wajah ke LCD device → packaging electron-builder.
- Mode lokal Ollama (2026-10-07): `src/main/ollama.ts` (list models + chat streaming via `/api/chat`), IPC `ollama:*`, view `LocalChat.tsx`, tombol "Lanjut mode lokal (Ollama)" di login (tanpa server). Settings `ollamaUrl`/`ollamaModel`. Terverifikasi E2E di Linux: app 2 jendela load, Ollama qwen2.5:1.5b menjawab. Jalankan di Linux: `npm run dev:linux` atau `electron . --no-sandbox --disable-gpu`.
- **Redesign jadi Dynamic Island + PC agent (2026-10-07)**: `main/windows.ts` `createIslandWindow` (frameless transparan always-on-top di atas-tengah; `ISLAND_SIZE` collapsed 260x22 / expanded 540×; `resizeIsland` tinggi dinamis). Renderer `island.html` + `IslandApp.tsx`: collapsed = garis abu-abu, hover → expand (IPC `island:set-state`/`island:resize`). Agent `main/agent.ts`: `parseIntent` (regex buka/open, cari/search, URL, path) + `AGENT_SYSTEM_PROMPT` (model balas JSON action) + `executeAction` (shell.openExternal/openPath, spawn app multi-platform). IPC `agent:ask`, `agent:open-path`, `agent:reveal-path`. Voice: TTS lokal `speechSynthesis` (id-ID), STT via Web Speech API (fallback catatan). Drag&drop file/folder → `webUtils.getPathForFile` (preload `files.getPath`). Mascot = GIF "mochi" firmware disalin ke `src/renderer/src/assets/mascot/` (blob hitam → ditampilkan di atas kartu island gelap). Terverifikasi via CDP: collapsed/expanded, `agent.ask` chat Ollama & aksi "buka vscode". Tray → panel NARA (login/dashboard/dll) tetap ada.

### Done (Rebuild Website Modern — React 19 + Vite + Tailwind CSS 4 + Three.js + FastAPI, 2026-10-14)
- **Rebuild Total Arsitektur Website**: Migrasi dari Vanilla HTML/CSS monolitik ke **React 19 + TypeScript + Vite + Tailwind CSS 4 + Lucide Icons + Three.js + Motion**. Legacy web di-backup aman ke `website_legacy/`.
- **API Client Terpadu (`src/api/naraApi.ts`)**: Terhubung langsung ke FastAPI backend (`http://localhost:8000/api/v1` atau tunnel publik), auto token JWT injection & refresh session, endpoint Auth (Email & Google GSI), Materials, Practice, AI Tutor, Devices MQTT, dan Personal Access Tokens (PAT).
- **Digital Twin 3D Konsol NARA (`NaraConsole3D.tsx`)**: Model 3D konsol handheld (bergaya PSP) interaktif dengan Three.js, visualisasi layar LCD IPS, tombol tactile, dual joystick analog, kamera vision, dan 7 hotspot komponen teknis.
- **Penyempurnaan Belajar & Kurikulum Adaptif (`BelajarPage.tsx`)**: Fetch materi real-time dari backend terfilter otomatis sesuai level pengguna (`SD`, `SMP`, `SMA`, `SMK`), pencarian materi, filter topik (Algoritma, Pemrograman, AI, Web), modal pembaca materi interaktif, dan tombol kirim mode belajar ke konsol fisik.
- **Latihan & Evaluasi Pintar (`LatihanPage.tsx`)**: Sesi kuis adaptif, penilaian otomatis skor persentase, kartu pembahasan jawaban salah (coret merah + kunci jawaban benar + penjelasan), dan embed video pembelajaran YouTube via `/api/v1/ai/youtube/search`.
- **Coding Lab & AI Code Doctor (`CodingLabPage.tsx`)**: In-browser execution Python & JavaScript, preset kode latensi dan logika NARA, tombol konsultasi interaktif ke AI Tutor ("Minta Saran AI"), dan tombol sinkronisasi mode `CODING_LAB` ke konsol fisik.
- **Multimodal Voice AI Tutor (`VoiceAiPage.tsx`)**: Integrasi pengenalan suara peramban (Web Speech Recognition) untuk input suara bahasa Indonesia (`id-ID`) dan Web Speech Synthesis untuk output suara AI alami, terhubung langsung ke model Groq LLM Llama 3.1 8B.
- **Security & Token Management (`SecurityAuthPage.tsx` & `AuthPage.tsx`)**: Input jenjang pendidikan terintegrasi saat registrasi, Google One-Tap GSI support, konfirmasi pairing device 6-digit via LCD, dan antarmuka manajemen Personal Access Token (PAT) untuk ekstensi VS Code (create & revoke).
- **Build Status**: Lulus build Vite (`npm run build` selesai 504ms) tanpa warning/error TypeScript di `website/`.

### Done (Nara Orbit — Multi-device Companion Ecosystem, 2026-10-15)
- **Konsep & Arsitektur (Referensi Coucou)**: Mengadopsi arsitektur `Louis-CFM/coucou` untuk membangun **Nara Orbit**: ekosistem pendukung IoT NARA yang menghubungkan PC Desktop, smartphone Android, ekstensi VS Code, dan konsol fisik ESP32-S3.
- **Nara Orbit Desktop (`nara-desktop`)**:
  - Implementasi **Orbit Phone Link TLS Server (`src/main/orbit-server.ts`)** di port 47821 dengan sertifikat TLS self-signed yang digenerate otomatis via OpenSSL/Node, fingerprint SHA-256 leaf DER, token pairing acak, dan QR code data URL (`orbit://pair?...`).
  - Menjalankan **Local Hook Server** di port 47822 HTTP untuk integrasi real-time dengan VS Code dan coding agents (Claude Code, Cursor, Antigravity CLI).
  - Integrasi MQTT bridge (`DeviceBridge`) dua arah: mengirim command `nara/device/{id}/command` saat menerima `naraIotCmd` dari Android, serta mem-broadcast telemetri konsol `nara/device/{id}/status` ke semua HP Android terpasang.
  - UI Dynamic Island (`IslandApp.tsx`): tombol 📱 dengan indikator status pairing, kartu modal QR code, dan **Approval Card** real-time (Allow/Deny) dengan timeout 120 detik. Lulus `typecheck` dan build `electron-vite build`.
- **Nara Orbit Android (`nara-orbit-android`)**:
  - Proyek Android native modern: **Kotlin + Jetpack Compose (Material 3 Dark Theme)**.
  - **Security & Pairing Protocol**: `Pairing.kt` & `PinnedTrustManager` memvalidasi fingerprint SHA-256 sertifikat TLS komputer; token disimpan terenkripsi di `EncryptedSharedPreferences`.
  - **Biometric Approvals**: `ApprovalSheet.kt` menggunakan Android `BiometricPrompt` (sidik jari / PIN layar) untuk konfirmasi eksekusi perintah terminal atau aksi berisiko dari komputer.
  - **IoT Remote Controller (`ConsoleControlScreen.kt`)**: Remote kontrol lengkap untuk konsol handheld `NARA-000001` (ganti mode `VOICE_WITH_AI`, `LEARNING`, `PRACTICE`, `CODING_LAB`; visualisasi joystick analog ADS1115 & tombol digital MCP23017; serta remote TTS).
  - **AI Companion Chat (`ChatScreen.kt`)**: Chatting interaktif dengan model lokal Ollama / Groq melalui tunneling TLS komputer tanpa perlu membuka laptop.
  - **Dynamic Island Overlay & Widgets**: Layanan floating overlay punch-hole camera (`IslandOverlayService.kt`) dan widget Android (`MochiMoodWidget`, `ConsoleStatusWidget`).
- **Nara Orbit Desktop (Coucou Modifikasi — Full NARA IoT & Educational Transformation, 2026-10-15)**:
  - Mengubah total arsitektur pills dan overview card Coucou: mengganti layanan dev pihak ketiga (Stripe, Vercel, Resend, Cal.com, Spotify, Crypto) dengan fitur utama ekosistem edukasi dan IoT NARA.
  - **Pills & Catalog (`pills.ts` & `state.ts`)**:
    - `DEFAULT_MAIN_PILL`: `"nara_console"` (Konsol IoT NARA Handheld ESP32-S3).
    - Default `activeIntegrations`: `["nara_tutor", "nara_belajar", "nara_latihan", "nara_coding"]`.
    - Kategori disesuaikan: `Konsol IoT NARA`, `Edukasi & Pembelajaran`, `Workspace & Koding`, `AI Tutor & Model`, `Coding Agents`, `Layanan & Integrasi`.
    - Integrasi AI chat default: `ai_ollama` terhubung langsung ke Ollama lokal (`http://localhost:11434`, model `qwen2.5:1.5b`).
  - **Dedicated NARA Views (`windows/src/views/nara.ts` & `integrations.ts`)**:
    - **`nara_console`**: Kontrol penuh konsol fisik ESP32-S3 (`NARA-000001`), ganti mode konsol (`VOICE_WITH_AI`, `LEARNING`, `PRACTICE`, `CODING_LAB`), pemantauan status hardware, serta input Text-to-Speech langsung ke speaker konsol.
    - **`nara_tutor`**: AI Tutor Multimodal responsif ramah siswa Indonesia (Groq Llama 3.1 & Ollama Qwen 2.5), dilengkapi topic chips (Loop, Variabel Python, Sensor IoT) dan input konsultasi interaktif.
    - **`nara_belajar`**: Kurikulum adaptif per jenjang (`SD`, `SMP`, `SMA`, `SMK`), visualisasi progres bab, dan tombol "Mulai Materi di Konsol" (sinkronisasi mode `LEARNING`).
    - **`nara_latihan`**: Sesi kuis interaktif adaptif, feedback langsung jawaban benar/salah, serta sinkronisasi skor.
    - **`nara_coding`**: In-browser code runner MicroPython/Python untuk konsol (LED Blink, Sensor Suhu, Logika Loop), tombol "Jalankan di Konsol", dan integrasi AI Code Doctor.
    - **`nara_vscode`**: Integrasi status aktif file koding dan linting dari ekstensi VS Code via Orbit Local Hook (:47822).
  - **Pengaturan & Integrasi (`settings/main.ts`)**:
  - **Build Status**: Lulus kompilasi cargo hook + Vite bundling (`npm run build` selesai 1.36s) tanpa error TypeScript di `windows/`.
- **Transformasi Karakter Maskot NARA & Animasi Opening Logo (`nara-orbit-desktop`) (2026-10-16)**:
  - **Karakter Maskot NARA (Foto 2)**: Menggantikan blob mochi generik dengan karakter resmi NARA:
    - Mantel bulu Royal Blue (`#1E56F0` / `#256BEF`) dengan gradien kedalaman halus.
    - Telinga rubah runcing dengan patch dalam putih, dan **coakan/notch segitiga khas pada sisi luar telinga kiri**.
    - **Dua titik alis oval putih** di atas mata yang bergerak ekspresif mengikuti pandangan.
    - **Mata bulat putih besar dengan pupil navy gelap dinamis** yang melacak kursor mouse secara interaktif, dilengkapi specular highlight glint putih berkilau dan kedipan alami.
    - **4 kumis melayang putih (2 pasang di pipi kiri dan kanan)** yang bergoyang dinamis.
    - Hidung putih lembut dan telapak cakar (paw) dengan pad putih.
  - **Animasi Pembuka Logo NARA (Foto 1)**:
    - Saat peluncuran desktop companion, card Dynamic Island membuka dengan backdrop midnight blue dan border neon royal blue.
    - Menampilkan teks logo resmi **"nara"** (Foto 1) ber-halo cahaya biru elektrik, efek animasi skala masuk *spring-ease*, dan gelombang kilau cahaya (*shimmer wave*) yang menyapu huruf.
    - Subtitle badge edukasi `"EDUKASI & IoT COMPANION"`.
    - Maskot Rubah NARA melompat masuk dengan animasi squash-and-stretch, melihat ke arah logo dan melambaikan cakar dengan ramah sebelum bertransisi mulus ke Dynamic Island ringkas.
  - **Build Status**: Lulus kompilasi TypeScript dan Vite build (`npm run build` selesai 1.40s) tanpa error di `windows/`.
- **Rebranding Total Coucou -> Nara (`nara-orbit-desktop`) (2026-10-16)**:
  - Mengubah seluruh kata dan istilah `Coucou`, `coucou`, dan `COUCOU` menjadi `Nara`, `nara`, dan `NARA` di seluruh repositori (539 file, 0 instance coucou tersisa).
  - Mengganti crate hook Rust `coucou-hook` menjadi `nara-hook` di `windows/hook/Cargo.toml`, `windows/package.json`, dan konfigurasi Tauri.
  - Memperbarui title tag HTML (`<title>Nara</title>`), seluruh kamus i18n (`strings.json`, `extra.json`), UI settings, serta teks bantuan interaktif.
  - Verifikasi: `cargo build --release -p nara-hook` sukses 100%, Vite & TypeScript build (`npm run build`) sukses tanpa error (1.66s).
- **Sistem Akun & Server-Managed AI Terpusat (`nara-orbit-desktop`) (2026-10-16)**:
  - **Layar Autentikasi Siswa NARA**: Menambahkan halaman `Akun NARA` di sidebar Settings (`shell.ts` & `settings/main.ts`) dengan opsi Masuk (`POST /api/v1/auth/login`) dan Daftar Akun Baru (`POST /api/v1/auth/register`) lengkap dengan pemilih jenjang pendidikan (`SD`, `SMP`, `SMA`, `SMK`).
  - **Profil Siswa Aktif**: Menampilkan lencana inisial nama, email, jenjang pendidikan aktif, status server terhubung, serta tombol Logout.
  - **Model AI Terpusat (Tanpa Pilihan Lokal/Manual)**: Menghapus opsi lokal Ollama, tombol `modelBtn` (dropdown "Pilih model"), menu `Chat` lama, dan tombol "Choose models" di HP Android. AI Tutor (`views/nara.ts` dan `views/chat.ts`) kini 100% langsung memanggil backend FastAPI `/api/v1/ai/tutor/conversations` menggunakan token JWT siswa (Groq Llama 3.1 8B tersentralisasi di server).
- **Rombak Total & Upgrade Ekstensi VS Code — NARA AI Code Companion v0.2.0 (`nara-vscode`) (2026-10-16)**:
  - **Identitas Visual Maskot Rubah NARA Resmi**: Mengganti ikon primitif menjadi maskot Rubah NARA resmi SVG & PNG (telinga runcing dengan notch segitiga di telinga kiri, 2 alis oval putih, mata ekspresif navy, kumis putih, dan aksen biru royal).
  - **Tampilan Antarmuka Cyber-Educational Glassmorphism**:
    - Header dinamis interaktif dengan avatar maskot, indikator level siswa (`SMA-10`), dan status koneksi server (🟢 Online / 🔴 Offline).
    - Banner konteks file editor aktif real-time (menampilkan nama file, bahasa, dan jumlah baris kode yang sedang diseleksi).
  - **Sistem 4 Tab Terpadu**:
    - 💬 **AI Tutor Copilot**: Chat interaktif dengan markdown parser canggih, prompt chips cepat (`💡 Jelaskan`, `🩺 Cari Bug`, `🧪 Unit Test`, `📝 Komentar`), serta blok kode dengan 3 tombol aksi: **📋 Salin**, **📥 Terapkan ke Editor** (langsung replace / insert ke kursor), dan **🔍 Bandingkan (Diff)** (side-by-side visual diff editor).
    - 🩺 **Code Doctor**: 1-Click *Jalankan & Analisis*, diagnosis error komprehensif ramah siswa, integrasi pesan linter/compiler real-time, dan pengukuran durasi eksekusi.
    - 🎮 **Konsol IoT ESP32-S3**: Remote kontrol konsol fisik langsung dari sidebar VS Code! Monitoring status `NARA-000001`, ganti mode (`CODING_LAB`, `LEARNING`, `PRACTICE`, `VOICE_WITH_AI`), dan kirim teks suara ke speaker konsol.
    - 👤 **Akun & Koneksi**: Form login email/password dan input PAT langsung dari sidebar (terverifikasi otomatis dengan `/auth/me`), pemilih jenjang pendidikan aktif, serta indikator kesehatan server dan Orbit Desktop Hook (:47822).
  - **Integrasi Editor Mendalam**:
    - **Dynamic Status Bar Item**: `$(sparkle) NARA: [Jenjang]` dengan menu aksi cepat pop-up (QuickPick).
    - **CodeLens In-Editor**: Tombol pintas `🦊 NARA: Jelaskan [Fungsi] | 🩺 Cek Bug` otomatis muncul di atas definisi fungsi dan kelas.
    - **Pintasan Keyboard**: `Ctrl+Alt+N M` (Menu Cepat), `Ctrl+Alt+N R` (Run & Doctor), `Ctrl+Alt+N E` (Explain Selection), `Ctrl+Alt+N F` (Fix Bugs).
  - **Build Status**: Lulus kompilasi TypeScript (`npm run compile`) dan berhasil dikemas ke dalam paket VSIX `nara-code-companion-0.2.0.vsix` via vsce.
- **Kompilasi Sukses Nara Orbit Android (`nara-orbit-android`) (2026-10-16)**:
  - Setup environment otomatis: OpenJDK 17 (Temurin 17.0.20.1) & Android SDK Command-line Tools (`platforms;android-35`, `build-tools;35.0.0`, `build-tools;34.0.0`, `platform-tools;37.0.1`).
  - Pembersihan resource: menghapus sisaCoucou widget XML usang dan deklarasi receiver yang rusak; menambahkan konstanta warna resmi `AccentBlue` (`#1E56F0`); mengganti ikon konsol ke `SportsEsports`.
  - Menghapus seluruh trigger ekspresi wajah konsol pada `ConsoleControlScreen.kt` dan `HomeScreen.kt`.
  - Verifikasi: `./gradlew assembleDebug` sukses 100% (`BUILD SUCCESSFUL in 8s`). File APK debug siap pasang: `app/build/outputs/apk/debug/app-debug.apk` (20 MB).
- **Transformasi Penuh NARA Orbit Android — Tahap 1, 2 & 3 Selesai (2026-10-16)**:
  - **Tahap 1 (Habit, Safety & Google Auth)**:
    - Login Google One-Tap native via Google Play Services Auth (`com.google.android.gms:play-services-auth:21.2.0`) terhubung ke FastAPI `POST /api/v1/auth/google`, plus form pendaftaran siswa & pemilih jenjang (`SD`, `SMP`, `SMA`, `SMK`).
    - Habit & Streak Manager (`StreakManager.kt`): menghitung streak belajar harian api 🔥, perolehan XP, dan status misi harian.
    - Kuis Kilat 1 Menit (`FlashcardScreen.kt`): 5 kartu flashcard adaptif (Python, IoT, Sirkuit, Logika) dengan umpan balik warna hijau/merah instan dan pembahasan singkat.
    - Rich Biometric Approval (`ApprovalLogManager.kt`): penaksir tingkat risiko otomatis (🟢 Rendah, 🟡 Sedang, 🔴 Tinggi), preview perintah monospaced, dan riwayat audit trail tersimpan rapi di tab Akun.
    - Notifikasi Status Konsol (`OrbitNotificationManager.kt`): pop-up notifikasi jika baterai konsol $\le 20\%$ dan pengingat belajar harian.
  - **Tahap 2 (Hardware & Interaksi Real-Time)**:
    - **Virtual IoT Sensor Lab (`VirtualSensorManager.kt` & `VirtualSensorScreen.kt`)**: membaca giroskop, kemiringan pitch/roll, sensor getar SW-420, dan sensor cahaya lux bawaan HP; mengalirkan telemetri secara live (10 Hz) ke komputer & konsol; generator cuplikan kode Python/MicroPython untuk latihan IoT tanpa perlu beli modul fisik!
    - **Touchscreen Gamepad Controller (`VirtualGamepadScreen.kt`)**: D-Pad responsif, tombol arcade (A, B, X, Y), tombol Select/Start, dan getaran haptic feedback (`Vibrator`).
    - **Voice Note to Console Speaker (`ConsoleControlScreen.kt`)**: opsi bicara langsung lewat speaker I2S konsol atau bertanya ke AI Tutor agar jawabannya disuarakan di konsol.
  - **Tahap 3 (AI Vision & Pengawasan Orang Tua)**:
    - **Camera Vision AI Scanner (`CameraVisionScreen.kt`)**: CameraX viewfinder real-time dengan tombol shutter & pemilih galeri; 2 mode cerdas (Pindai Kode/Buku Cetak & Kenali Komponen Elektronik/Gelang Resistor) terhubung langsung ke multimodal endpoint FastAPI `POST /api/v1/ai/vision`.
    - **Mode Orang Tua & Pengawas (`ParentalDashboardScreen.kt`)**: proteksi PIN 4-digit, laporan mingguan total waktu belajar aktif dan akurasi kuis, pengaturan batas waktu layar harian (30–90 menit), serta tombol darurat kunci/tidurkan konsol jarak jauh (*Remote Sleep*).
  - **Build Status**: Lulus kompilasi `./gradlew assembleDebug` (`BUILD SUCCESSFUL in 2s`). APK debug siap pakai: `app/build/outputs/apk/debug/app-debug.apk` (23 MB).
- **Deployment ke Server Debian CasaOS (`192.168.1.6:8000`) (2026-10-16)**:
  - **Sinkronisasi Kode Backend FastAPI (`nara-server/app`)**: Berhasil menyinkronkan seluruh modul backend terbaru ke server (`/home/zra/nara-server/app`), mencakup Personal Access Tokens (PAT) router, Coding Lab sandbox, devices pairing & commands, practice session question IDs, dan AI router.
  - **Alembic Database Migrations**: 4 migrasi berhasil dijalankan di database PostgreSQL server (`nara-postgres`):
    1. `20260921_00`: Initial schema
    2. `20260921_01`: Pairing expiry timestamp
    3. `20260921_02`: Tabel `personal_access_tokens` (PAT)
    4. `20260921_03`: `question_ids` JSON pada sesi latihan
  - **Deploy Website Frontend Modern (React 19 + Vite + Tailwind CSS 4)**: Hasil build bundle `website/dist` dikemas dan dideploy ke `/home/zra/nara-server/static/website/`.
  - **Docker Compose & Mount**: Container `nara-api` berhasil di-recreate dengan volume mount `./migrations`, `./seeds`, `./curriculum`, `./app`, dan `./static`.
  - **Verifikasi Operasional**:
    - `GET http://192.168.1.6:8000/health/ready` $\rightarrow$ `{"status":"ready","database":"ok"}`
    - `GET http://192.168.1.6:8000/` $\rightarrow$ `200 OK` (Web UI Modern Vite aktif)
    - `GET http://192.168.1.6:8000/openapi.json` $\rightarrow$ endpoint `/api/v1/auth/tokens` dan seluruh rute aktif.

### Done (Perbaikan Mismatch & Konflik Kode Ekosistem NARA — 2026-11-14)
- **Fix Device Identifier (HTTP 422 Fix)**: `app/devices/router.py` diubah agar endpoint `/{device_identifier}/commands`, `/{device_identifier}/pair`, `get_device`, dan `update_device` menerima string (`"NARA-001"`) maupun angka (`3`) secara fleksibel, mencegah error HTTP 422 saat dashboard web atau Orbit mengirim ID konsol.
- **Fix Case-Insensitive Mode Change**: `nara-esp32/main/main.c` menggunakan `strcasecmp` untuk parsing mode MQTT (`voice_with_ai`, `learning`, `practice`, `coding_lab`) serta alias (`belajar`, `latihan`, `voice`, `coding`), dan `website_backup_react/src/api/naraApi.ts` menormalkan mode ke lowercase (`mode.toLowerCase()`).
- **Fix MQTT Pairing Command**: `main.c` mendukung `show_pairing_code` maupun `pair`, dan `app/devices/router.py` mempublikasikan `pair` ke MQTT agar kode 6-digit selalu tampil di layar TFT konsol.
- **Fix Wi-Fi RSSI Startup Sequence**: `app_main` di `main.c` memulai Wi-Fi (`esp_wifi_set_mode(WIFI_MODE_STA); esp_wifi_start()`) sebelum memanggil `wifi_manager_select_best_profile`, mengatasi error `ESP_ERR_WIFI_NOT_STARTED` sehingga pemindaian sinyal Wi-Fi terkuat berjalan lancar.
- **Fix Auto-Resolve Tingkat Kelas**: Menghapus hardcode `&education_level=SD` dan `"education_level": "SD"` di `learn.c` dan `voice_api.c`. Backend FastAPI (`app/devices/learn.py` & `app/devices/voice.py`) secara otomatis melakukan resolusi tingkat kelas siswa (`SMK-11`, `SMP-8`, dll) dari tabel `device_pairings`.
- **Fix TTS Audio Pembahasan Jawaban Salah**: Menambahkan field `tts_url` pada `AnswerCheckResult` di `app/practice/schemas.py`, serta endpoint streaming audio WAV mentah 16kHz mono `GET /api/v1/devices/learn/speak/audio` di `app/devices/learn.py`. Konsol kini dapat langsung mendownload dan membacakan pembahasan suara saat jawaban siswa salah via `voice_api_speak_url(tts_url)`.

### Done (Perampingan Repositori — 2026-11-16)
- **Penghapusan Klien Pendukung Eksternal**: Menghapus direktori `nara-orbit-desktop`, `nara-desktop`, `nara-orbit-android`, dan `nara-vscode`, serta installer riset `Taby-mac-arm64.dmg` (~2.6 GB ruang disk dibebaskan).
- **Fokus Ekosistem Inti**: Memusatkan pengembangan pada tiga pilar utama:
  1. **Firmware Konsol Fisik**: `nara-esp32` (ESP32-S3, TFT SPI ILI9341, I2C Gamepad, I2S Audio).
  2. **Backend Terpadu**: `nara-server` (FastAPI, PostgreSQL, HiveMQ MQTT, AI Gemini/Groq Voice).
  3. **Portal Pembelajaran**: `website` (Portal Web Siswa, Kurikulum, Latihan, Coding Lab, Device Hub).

## Working dirs
- Server: `D:\NARA\nara-server` (docker compose di sini).
- Website: `D:\NARA\website`.
- Firmware: `D:\NARA\nara-esp32`.
- Materi/proyek: `D:\NARA\materi`.
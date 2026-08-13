# NARA — Project Memory & Environment

## Goal
Bangun & selesaikan ekosistem NARA: firmware ESP32-S3 (board `bread-compact-wifi-s3cam`), server FastAPI, dan website agar saling terhubung; perbaiki error server & auth (login Google).

## Environment
- Bahasa komunikasi: Indonesian.
- Shell: PowerShell 5.1 (pakai `;` + `if ($?)`; PowerShell memotong tanda kutip ganda ke curl → selalu pakai `--data-binary "@file.json"`).
- ESP-IDF v6.0.1 terinstal & build LOKAL JALAN: `D:\.espressif\v6.0.1\esp-idf`, toolchain `C:\Users\User\.espressif\tools\xtensa-esp-elf\esp-15.2.0_20251204`, Python env `idf6.0_py3.11_env`. Aktifkan via `. "D:\.espressif\v6.0.1\esp-idf\export.ps1"` lalu `idf.py build` (target esp32s3). Build dir lama bisa terkunci proses python lain → kill dulu.
- Board ESP32-S3 WROOM N16R8 CAM: pinout identik Xiaozhi `bread-compact-wifi-s3cam` (`C:\Users\User\Desktop\xiaozhi-esp32\main\boards\bread-compact-wifi-s3cam\config.h`). GPS/FATFS tambahan memang diperbolehkan sebagai ekstensi.
- `.env` server (aktual): `AI_PROVIDER=groq`, `AI_API_KEY=gsk_...`, `AI_BASE_URL` kosong, `AI_MODEL=llama-3.1-8b-instant` (ubah dari deepseek/router lama); `PUBLIC_API_URL`/`WEBSITE_URL=https://a0e0-140-213-200-210.ngrok-free.app`, `JWT_SECRET=nara-dev-jwt-secret-change-in-production`; `GOOGLE_CLIENT_ID=353734360250-oldg0l720jhn12344ojfq4svtd3ctrec.apps.googleusercontent.com` (sudah diisi; endpoint `/auth/google/config` mengembalikan client_id ini).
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
- Health pakai `session.execute(text("SELECT 1"))`; callback Paho v2 `_on_connect`/`_on_disconnect`; handler MQTT via `asyncio.run_coroutine_threadsafe` + `_schedule_handler`; `command_id` dalam publish; validasi `DeviceStatus`; auto-register device baru saat status masuk; Mosquitto anonymous off.
- Google auth: setting `GOOGLE_CLIENT_ID`, `google-auth==2.37.0`, `POST /api/v1/auth/google`, `GET /api/v1/auth/google/config`, `GoogleLoginRequest`. Krusial: `UserResponse.model_config={"from_attributes":True}` (fix register 500).
- CORS: `allow_origins` = `CORS_ORIGINS` + `"null"`, `allow_credentials=False`.
- Fix server crash startup: tambah dependency `requests==2.32.3` (dibutuhkan `google.auth.transport.requests`).
- Auth smoke test lulus: register 201 (row users id15 STUDENT), login password salah 401, login akun tidak dikenal 401, login benar → token, `/auth/me` valid 200, token invalid 401, `/auth/google/config` 200 `{"client_id":""}`.

### Done (website)
- `init()` async validasi sesi via `/auth/me` sebelum `showApp()`; `_fetch` tangkap network error "Server tidak dapat dihubungi..."; login divalidasi `access_token`+`user`; register → pesan "Akun berhasil dibuat, silakan login" (login ulang, bukan auto-masuk); Google GSI (script, tombol, `googleLogin`, polling render); `window.NARA_API_BASE` override. `node --check` pass.

### Done (firmware)
- `hardware.c`/`hardware.h`: driver ILI9341 via `esp_lcd` (SPI3_HOST, backlight 38), INMP441 I2S RX, MAX98357 I2S TX, `nara_display_status` di main.c; init non-fatal; `nara_config.h` pin & camera OV2640; CMakeLists +esp_lcd/+esp_driver_i2s; README diperbarui. Contract check pass.
- **ESP-IDF v6.0.1 build fix**: `mqtt` & `json` dipindah ke Component Manager → `main/idf_component.yml` dengan `espressif/mqtt`, `espressif/cjson`, `espressif/esp_lcd_ili9341` (ILI9341 dihapus dari IDF v6, header baru `esp_lcd_ili9341.h`); CMakeLists REQUIRES `cjson` + `esp_lcd_ili9341`. Build penuh sukses (`nara-esp32.bin`).
- **LCD landscape**: swap_xy+mirror di hardware.c (240x320 → 320x240); jika orientasi terbalik, ubah `esp_lcd_panel_mirror(panel, true, false)`.
- **UI display baru**: header bar biru + aksen pink, judul besar centered, kotak status ber-border, info kecil; glyph `!` `?` `/` `_`.
- **Halaman provisioning diperbagus** ala branding NARA (`page_handler`): background biru, kartu putih shadow 6px, logo dot pink, auto-refresh scan 15s, sort by RSSI, tombol "Menyimpan..."; `save_handler` halaman sukses pink + spinner + SSID dipilih (snprintf buffer 2048). Flash free ~5% (cukup).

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
- Flash firmware ke board (device ID `NARA-000001`), verifikasi: LCD landscape, MQTT connect ke HiveMQ via tunnel, status online tampil di dashboard, command `set_mode` diterima.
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

## Working dirs
- Server: `D:\NARA\nara-server` (docker compose di sini).
- Website: `D:\NARA\website`.
- Firmware: `D:\NARA\nara-esp32`.
- Materi/proyek: `D:\NARA\materi`.
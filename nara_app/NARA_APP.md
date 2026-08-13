# NARA App — Dokumentasi Aplikasi Flutter Android

Aplikasi klien NARA berbasis **Flutter (Android)** yang terhubung ke server FastAPI NARA dan mereplikasi fitur website NARA dalam bentuk yang lebih praktis untuk dipakai dari HP.

## Status Proyek

- **Platform:** Flutter (Android) — bisa dites via hot reload di device/emulator, atau Flutter web untuk cepat.
- **Catatan:** Expo Go khusus React Native; Flutter tidak memakai Expo. Testing dilakukan lewat `flutter run`.
- **Saat ini:** Project baru (boilerplate). Belum ada kode aplikasi — API client, auth, screen, dsb. masih dikerjakan.

## Arsitektur

```
D:\NARA\nara_app\
├── android/                    → Konfigurasi build Android
├── lib/
│   ├── main.dart               → Entry point aplikasi
│   ├── api/                    → API client (Dio) + model
│   ├── auth/                   → Login/Register/Google OAuth
│   ├── state/                  → State management (Provider/Riverpod)
│   ├── screens/                → 8 screen utama
│   │   ├── login_screen.dart
│   │   ├── dashboard_screen.dart
│   │   ├── belajar_screen.dart
│   │   ├── latihan_screen.dart
│   │   ├── coding_screen.dart
│   │   ├── tutor_screen.dart
│   │   ├── progress_screen.dart
│   │   ├── device_screen.dart
│   │   └── profile_screen.dart
│   └── widgets/                → Widget reusable (kartu, pill, dsb.)
└── test/
    └── widget_test.dart
```

## Fitur (mengikuti website)

| Fitur | Endpoint API | Keterangan |
|-------|-------------|------------|
| Auth JWT | `POST /api/v1/auth/login`, `/register`, `/auth/me` | Login email/password + simpan token |
| Google OAuth | `GET /auth/google/config`, `POST /auth/google` | Login via Google ID token |
| Dashboard | `GET /progress/summary`, `GET /devices` | Ringkasan progress + status device |
| Belajar | `GET /materials`, `GET /materials/{id}` | Daftar & isi materi (pagination/buku) |
| Latihan | `POST /practice/sessions`, `/submit` | Soal, submit, skor, pembahasan + video |
| Coding Lab | `GET /coding-lab/exercises`, `POST /submit` | Jalankan & submit kode |
| AI Tutor | `POST /ai/tutor/conversations`, `/messages` | Chat AI tutor |
| Progress | `GET /progress/summary` | Progress per materi & mapel |
| Device | `GET /devices`, `POST /devices/{id}/commands` | Status device, kirim command `set_mode` |
| Realtime | `WS /ws?token=...` | Update status device live |

## API Contract (ringkas)

Base URL: `http://localhost:8000/api/v1` (dev) / tunnel ngrok (publik).

Auth header: `Authorization: Bearer <access_token>`

| Method | Path | Body | Response |
|--------|------|------|----------|
| POST | `/auth/register` | `{name, email, password, education_level}` | `{access_token, refresh_token, user}` |
| POST | `/auth/login` | `{email, password}` | `{access_token, refresh_token, user}` |
| POST | `/auth/google` | `{credential}` | `{access_token, refresh_token, user}` |
| GET | `/auth/me` | — | `{id, name, email, education_level, ...}` |
| PATCH | `/auth/me` | `{name?, education_level?, grade?}` | `{user}` |
| GET | `/materials` | query: `?education_level=` | `{items: [...]}` |
| GET | `/materials/{id}` | — | `{id, title, content, subject, ...}` |
| GET | `/progress/summary` | — | `{completed, total_materials, streak, by_subject}` |
| POST | `/progress/start` | `{material_id}` | — |
| PATCH | `/progress/{id}` | `{completed: true}` | — |
| POST | `/practice/sessions` | `{education_level, question_count}` | `{session_id, questions: []}` |
| POST | `/practice/sessions/{id}/submit` | `[{question_id, answer}]` | `{total_score, max_score, percentage, answers: []}` |
| GET | `/coding-lab/exercises` | — | `{items: [...]}` |
| POST | `/coding-lab/exercises/{id}/submit` | `{code}` | `{status, output, score, analysis}` |
| POST | `/ai/tutor/conversations` | `{education_level, subject}` | `{conversation_id, content}` |
| POST | `/ai/tutor/conversations/{id}/messages` | `{content}` | `{content}` |
| GET | `/ai/youtube/search` | query: `?q=&level=` | `{items: [{embed_url, title, ...}]}` |
| GET | `/devices` | — | `{items: [{id, name, status, mode}]}` |
| POST | `/devices/{id}/commands` | `{command, payload}` | `{command_id, status}` |
| WS | `/ws?token=` | — | `{event: 'device_status', data: {...}}` |

## Setup & Menjalankan

```powershell
cd D:\NARA\nara_app
flutter pub get
flutter run                    # Android device/emulator (hot reload)
flutter run -d chrome          # Opsional: test cepat di browser
flutter build apk --debug      # Build APK debug
```

> Device Android & laptop harus di jaringan yang sama, dan API harus bisa diakses device
> (jangan `localhost` dari HP — gunakan `http://<IP-laptop>:8000` atau tunnel ngrok).

## Menghubungkan ke Server

- **Dev lokal:** `http://localhost:8000/api/v1`
- **Publik (ngrok):** `https://a0e0-140-213-200-210.ngrok-free.app/api/v1` (URL berubah tiap restart ngrok)
- WebSocket realtime: `ws://<host>/ws?token=<jwt>`

Base URL dikelola lewat konstanta di `lib/api/` agar mudah diganti saat pindah mode.

## Perbedaan dengan Website

| Aspek | Website | App Flutter |
|-------|---------|-------------|
| Google OAuth | GSI script browser | `google_sign_in` plugin |
| State | Vanilla JS + DOM | Provider/Riverpod |
| Realtime | WebSocket native | `web_socket_channel` |
| Penyimpanan token | localStorage | `shared_preferences` |

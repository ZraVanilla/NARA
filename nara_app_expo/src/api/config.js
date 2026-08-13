import Constants from 'expo-constants';

// Server NARA (Debian) — dapat diakses dari HP selama satu jaringan/LAN.
// Ganti ke IP server jika berubah, atau gunakan tunnel untuk akses luar.
export const API_BASE = 'http://192.168.1.14:8000/api/v1';
export const WS_URL = 'ws://192.168.1.14:8000/ws';

// Google OAuth — WAJIB memakai Web client ID yang SAMA dengan GOOGLE_CLIENT_ID
// di server, supaya ID token punya audience yang cocok saat diverifikasi.
export const GOOGLE_CLIENT_ID =
  '353734360250-oldg0l720jhn12344ojfq4svtd3ctrec.apps.googleusercontent.com';

// Expo username (akun https://expo.dev) — dipakai untuk redirect auth.expo.io
// saat login Google via Expo Go. Ganti sesuai akunmu.
export const EXPO_USERNAME = 'zraa';

// Override via app.json extra (misal untuk build publik):
export function getBaseUrl() {
  const extra = Constants.expoConfig?.extra;
  return extra?.API_BASE || API_BASE;
}

export function getWsUrl() {
  const extra = Constants.expoConfig?.extra;
  return extra?.WS_URL || WS_URL;
}
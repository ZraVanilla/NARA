import { useEffect, useState } from 'react';
import * as AuthSession from 'expo-auth-session';
import * as Google from 'expo-auth-session/providers/google';
import * as WebBrowser from 'expo-web-browser';
import { GOOGLE_CLIENT_ID, EXPO_USERNAME } from '../api/config';

WebBrowser.maybeCompleteAuthSession();

// Redirect URI via Expo auth proxy — bekerja di Expo Go tanpa build native.
// Auth proxy harus diizinkan sebagai redirect URI di Google Cloud Console:
//   Authorized redirect URIs → https://auth.expo.io/@USERNAME/narasi-ai
export function makeGoogleRedirectUri() {
  return AuthSession.makeRedirectUri({
    useProxy: true,
  });
}

export function useGoogleLogin({ onSuccess, onError } = {}) {
  const [busy, setBusy] = useState(false);
  const [configError, setConfigError] = useState(null);

  const [request, response, promptAsync] = Google.useAuthRequest(
    {
      clientId: GOOGLE_CLIENT_ID,
      selectAccount: true,
      scopes: ['openid', 'email', 'profile'],
    },
    {
      useProxy: true,
    },
  );

  useEffect(() => {
    if (!response) return;
    if (response.type === 'success') {
      const idToken =
        response.params?.id_token || response.authentication?.idToken;
      if (idToken) {
        onSuccess?.(idToken);
      } else {
        onError?.('ID token Google tidak ditemukan di respons login.');
      }
    } else if (response.type === 'error') {
      onError?.('Login Google dibatalkan atau gagal.');
    }
    // type === 'cancel' / 'dismiss' → user menutup browser, tidak error.
  }, [response, onSuccess, onError]);

  const signIn = async () => {
    if (!request) {
      setConfigError(
        'Request login Google belum siap. Pastikan EXPO_USERNAME sudah diisi di src/api/config.js.',
      );
      return;
    }
    setBusy(true);
    setConfigError(null);
    try {
      await promptAsync();
    } catch (e) {
      onError?.(e.message || 'Terjadi kesalahan saat login Google.');
    } finally {
      setBusy(false);
    }
  };

  return { signIn, busy, configError, redirectUri: makeGoogleRedirectUri() };
}
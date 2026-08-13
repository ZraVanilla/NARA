import React, { useState } from 'react';
import {
  KeyboardAvoidingView,
  Platform,
  ScrollView,
  StyleSheet,
  Text,
  View,
  Pressable,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow } from '../theme';
import { Button } from '../components/Button';
import { Input } from '../components/Input';
import { useAuth } from '../context/AuthContext';
import { useGoogleLogin } from '../hooks/useGoogleLogin';

function Logo() {
  return (
    <View style={styles.logo}>
      <View style={styles.logoDot} />
      <Text style={styles.logoText}>NarasiAi</Text>
    </View>
  );
}

export default function LoginScreen({ onSwitchToRegister, onGoogleLogin }) {
  const { login, googleLogin, error } = useAuth();
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [loading, setLoading] = useState(false);
  const [localError, setLocalError] = useState(null);
  const [googleLoading, setGoogleLoading] = useState(false);

  const { signIn } = useGoogleLogin({
    onSuccess: async (idToken) => {
      setGoogleLoading(true);
      try {
        await googleLogin(idToken);
      } catch (e) {
        setLocalError(e.message);
      } finally {
        setGoogleLoading(false);
      }
    },
    onError: (msg) => setLocalError(msg),
  });

  const doLogin = async () => {
    if (!email.trim() || !password) {
      setLocalError('Isi email dan password terlebih dahulu.');
      return;
    }
    setLoading(true);
    setLocalError(null);
    try {
      await login(email.trim(), password);
    } catch (e) {
      setLocalError(e.message);
    } finally {
      setLoading(false);
    }
  };

  const doGoogle = async () => {
    if (googleLoading) return;
    setLocalError(null);
    await signIn();
  };

  return (
    <SafeAreaView style={styles.safe}>
      <KeyboardAvoidingView
        behavior={Platform.OS === 'ios' ? 'padding' : undefined}
        style={styles.flex}
      >
        <ScrollView
          contentContainerStyle={styles.scroll}
          keyboardShouldPersistTaps="handled"
        >
          <View style={styles.container}>
            <View style={styles.header}>
              <Logo />
              <Text style={styles.subtitle}>
                Belajar KKA jadi seru bareng AI Tutor dan perangkat NarasiAi.
              </Text>
            </View>

            <View style={styles.card}>
              <Text style={styles.cardTitle}>Masuk</Text>

              {(localError || error) && (
                <View style={styles.errorBox}>
                  <Text style={styles.errorText}>{localError || error}</Text>
                </View>
              )}

              <Input
                label="Email"
                value={email}
                onChangeText={setEmail}
                placeholder="nama@email.com"
                keyboardType="email-address"
              />
              <Input
                label="Password"
                value={password}
                onChangeText={setPassword}
                placeholder="••••••••"
                secureTextEntry
              />

              <Button
                title="Masuk"
                onPress={doLogin}
                loading={loading}
                disabled={loading}
              />

              <View style={styles.switch}>
                <Text style={styles.switchText}>Belum punya akun? </Text>
                <Pressable onPress={onSwitchToRegister}>
                  <Text style={styles.switchLink}>Daftar</Text>
                </Pressable>
              </View>
            </View>

            {onGoogleLogin && (
              <>
                <View style={styles.dividerRow}>
                  <View style={styles.dividerLine} />
                  <Text style={styles.dividerText}>atau</Text>
                  <View style={styles.dividerLine} />
                </View>
                <Button
                  title={googleLoading ? 'Memproses...' : 'Masuk dengan Google'}
                  variant="white"
                  onPress={doGoogle}
                  disabled={googleLoading}
                />
              </>
            )}
          </View>
        </ScrollView>
      </KeyboardAvoidingView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  flex: { flex: 1 },
  scroll: { flexGrow: 1, justifyContent: 'center', padding: 20 },
  container: { width: '100%', maxWidth: 440, alignSelf: 'center' },
  header: { alignItems: 'center', marginBottom: 32 },
  logo: { flexDirection: 'row', alignItems: 'center', gap: 8, marginBottom: 8 },
  logoDot: {
    width: 12,
    height: 12,
    borderRadius: 6,
    backgroundColor: colors.pink,
    borderWidth: 2,
    borderColor: colors.black,
  },
  logoText: { fontSize: 28, fontWeight: '800', letterSpacing: -1, color: colors.black },
  subtitle: {
    textAlign: 'center',
    color: colors.muted,
    fontWeight: '500',
    fontSize: 14,
    paddingHorizontal: 16,
  },
  card: {
    backgroundColor: colors.white,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 16,
    padding: 28,
    ...shadow,
  },
  cardTitle: { fontSize: 24, fontWeight: '800', marginBottom: 20, color: colors.black },
  errorBox: {
    backgroundColor: colors.pink,
    borderWidth: 2,
    borderColor: colors.black,
    borderRadius: 8,
    padding: 12,
    marginBottom: 16,
  },
  errorText: { color: colors.white, fontWeight: '600', fontSize: 14 },
  switch: { flexDirection: 'row', justifyContent: 'center', marginTop: 16 },
  switchText: { color: colors.muted, fontSize: 14 },
  switchLink: { color: colors.blue, fontWeight: '700', fontSize: 14 },
  dividerRow: { flexDirection: 'row', alignItems: 'center', marginVertical: 16, gap: 12 },
  dividerLine: { flex: 1, height: 1, backgroundColor: 'rgba(17,17,17,0.15)' },
  dividerText: { fontWeight: '700', color: 'rgba(17,17,17,0.7)' },
});
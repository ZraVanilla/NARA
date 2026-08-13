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

const LEVELS = ['SD', 'SMP', 'SMA'];

export default function RegisterScreen({ onSwitchToLogin }) {
  const { register } = useAuth();
  const [name, setName] = useState('');
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [level, setLevel] = useState('SD');
  const [loading, setLoading] = useState(false);
  const [localError, setLocalError] = useState(null);

  const doRegister = async () => {
    if (!name.trim() || !email.trim() || !password) {
      setLocalError('Lengkapi semua kolom terlebih dahulu.');
      return;
    }
    if (password.length < 6) {
      setLocalError('Password minimal 6 karakter.');
      return;
    }
    setLoading(true);
    setLocalError(null);
    try {
      await register({
        name: name.trim(),
        email: email.trim(),
        password,
        education_level: level,
      });
    } catch (e) {
      setLocalError(e.message);
    } finally {
      setLoading(false);
    }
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
            <View style={styles.card}>
              <Text style={styles.cardTitle}>Buat Akun</Text>

              {localError && (
                <View style={styles.errorBox}>
                  <Text style={styles.errorText}>{localError}</Text>
                </View>
              )}

              <Input label="Nama" value={name} onChangeText={setName} placeholder="Nama lengkap" />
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
                placeholder="Minimal 6 karakter"
                secureTextEntry
              />

              <View style={styles.formGroup}>
                <Text style={styles.label}>Jenjang Pendidikan</Text>
                <View style={styles.levelRow}>
                  {LEVELS.map((lv) => (
                    <Pressable
                      key={lv}
                      onPress={() => setLevel(lv)}
                      style={[
                        styles.levelPill,
                        level === lv && { backgroundColor: colors.black },
                      ]}
                    >
                      <Text
                        style={[
                          styles.levelPillText,
                          level === lv && { color: colors.white },
                        ]}
                      >
                        {lv}
                      </Text>
                    </Pressable>
                  ))}
                </View>
              </View>

              <Button
                title="Daftar"
                variant="pink"
                onPress={doRegister}
                loading={loading}
                disabled={loading}
              />

              <View style={styles.switch}>
                <Text style={styles.switchText}>Sudah punya akun? </Text>
                <Pressable onPress={onSwitchToLogin}>
                  <Text style={styles.switchLink}>Masuk</Text>
                </Pressable>
              </View>
            </View>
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
  formGroup: { marginBottom: 16 },
  label: { marginBottom: 6, fontWeight: '600', fontSize: 14, color: colors.black },
  levelRow: { flexDirection: 'row', gap: 10 },
  levelPill: {
    paddingHorizontal: 24,
    paddingVertical: 10,
    borderRadius: 20,
    borderWidth: border.width,
    borderColor: colors.black,
    backgroundColor: colors.white,
  },
  levelPillText: { fontWeight: '700', fontSize: 14, color: colors.black },
  switch: { flexDirection: 'row', justifyContent: 'center', marginTop: 16 },
  switchText: { color: colors.muted, fontSize: 14 },
  switchLink: { color: colors.blue, fontWeight: '700', fontSize: 14 },
});
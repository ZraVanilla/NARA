import React, { useCallback, useEffect, useState } from 'react';
import {
  ScrollView,
  StyleSheet,
  Text,
  View,
  Pressable,
  ActivityIndicator,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow, shadowSm } from '../theme';
import { Card } from '../components/Card';
import { useAuth } from '../context/AuthContext';
import { useRealtime } from '../hooks/useRealtime';
import * as api from '../api';

const QUICK_ACTIONS = [
  { icon: '📖', label: 'Belajar', color: colors.blue, target: 'Belajar' },
  { icon: '✏️', label: 'Latihan', color: colors.pink, target: 'Latihan' },
  { icon: '💻', label: 'Coding Lab', color: colors.black, target: 'CodingLab' },
  { icon: '🤖', label: 'AI Tutor', color: colors.pink, target: 'Tutor' },
];

export default function DashboardScreen({ navigation }) {
  const { user } = useAuth();
  const [progress, setProgress] = useState(null);
  const [device, setDevice] = useState(null);
  const [loadingProgress, setLoadingProgress] = useState(true);

  const load = useCallback(async () => {
    try {
      const p = await api.getProgress();
      setProgress(p);
    } catch {
      setProgress(null);
    }
    try {
      const devices = await api.getDevices();
      setDevice(devices.length ? devices[0] : null);
    } catch {
      setDevice(null);
    }
    setLoadingProgress(false);
  }, []);

  useEffect(() => {
    load();
  }, [load]);

  const onRealtime = useCallback(
    (msg) => {
      if (msg.event === 'device_status') {
        setDevice((prev) => ({
          ...(prev || {}),
          status: msg.data?.status || prev?.status,
          mode: msg.data?.mode || prev?.mode,
        }));
      }
    },
    [],
  );

  useRealtime(onRealtime);

  const name = user?.name || user?.full_name || 'User';
  const pct = progress?.total_materials
    ? Math.round((progress.completed / progress.total_materials) * 100)
    : 0;
  const isOnline = device?.status === 'online';

  return (
    <SafeAreaView style={styles.safe} edges={['top']}>
      <ScrollView contentContainerStyle={styles.scroll} showsVerticalScrollIndicator={false}>
        <View style={styles.header}>
          <Text style={styles.greeting}>Selamat datang,</Text>
          <Text style={styles.name}>{name}!</Text>
          <Text style={styles.sub}>
            Jenjang: {user?.education_level || '--'}
          </Text>
        </View>

        <View style={styles.grid2}>
          <Card color={colors.blue} style={styles.progressCard}>
            <Text style={[styles.cardLabel, { color: colors.white }]}>
              PROGRES BELAJAR
            </Text>
            {loadingProgress ? (
              <ActivityIndicator color={colors.white} style={{ marginVertical: 16 }} />
            ) : (
              <>
                <Text style={[styles.progressBig, { color: colors.white }]}>
                  {pct}%
                </Text>
                <View style={styles.progressTrack}>
                  <View style={[styles.progressFill, { width: `${pct}%` }]} />
                </View>
                <Text style={[styles.progressSub, { color: colors.white }]}>
                  {progress?.completed || 0} / {progress?.total_materials || 0} materi selesai
                </Text>
              </>
            )}
          </Card>

          <Card color={colors.black} style={styles.deviceCard}>
            <Text style={[styles.cardLabel, { color: colors.white }]}>
              NARA DEVICE
            </Text>
            <View style={styles.deviceRow}>
              <View
                style={[
                  styles.statusDot,
                  { backgroundColor: isOnline ? colors.blue : colors.pink },
                ]}
              />
              <Text style={[styles.deviceName, { color: colors.white }]}>
                {device?.name || 'Tidak terhubung'}
              </Text>
            </View>
            <Text style={styles.deviceDetail}>
              {device?.status || 'offline'} · {device?.mode || '--'}
            </Text>
          </Card>
        </View>

        <Text style={styles.sectionTitle}>Menu Utama</Text>
        <View style={styles.grid4}>
          {QUICK_ACTIONS.map((a) => (
            <Pressable
              key={a.label}
              style={styles.quickItem}
              onPress={() => navigation.navigate(a.target)}
            >
              <Card style={styles.quickCard}>
                <Text style={styles.quickIcon}>{a.icon}</Text>
                <Text style={styles.quickLabel}>{a.label}</Text>
              </Card>
            </Pressable>
          ))}
        </View>
      </ScrollView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  scroll: { padding: 16, paddingBottom: 100 },
  header: { marginBottom: 20 },
  greeting: { fontSize: 20, fontWeight: '700', color: colors.black },
  name: { fontSize: 28, fontWeight: '800', color: colors.black, marginTop: 2 },
  sub: { color: colors.muted, fontWeight: '500', marginTop: 4, fontSize: 14 },
  grid2: { flexDirection: 'row', gap: 12, marginBottom: 24 },
  progressCard: { flex: 1, ...shadow, padding: 16 },
  deviceCard: { flex: 1, ...shadow, padding: 16 },
  cardLabel: {
    fontSize: 11,
    fontWeight: '800',
    textTransform: 'uppercase',
    opacity: 0.9,
    letterSpacing: 0.5,
  },
  progressBig: { fontSize: 42, fontWeight: '800', marginVertical: 8 },
  progressTrack: {
    height: 10,
    borderRadius: 5,
    borderWidth: 2,
    borderColor: colors.black,
    backgroundColor: 'rgba(255,255,255,0.3)',
    overflow: 'hidden',
  },
  progressFill: { height: '100%', backgroundColor: colors.white, borderRadius: 3 },
  progressSub: { marginTop: 10, opacity: 0.9, fontSize: 12 },
  deviceRow: { flexDirection: 'row', alignItems: 'center', marginTop: 12 },
  statusDot: {
    width: 8,
    height: 8,
    borderRadius: 4,
    marginRight: 8,
    borderWidth: 1,
    borderColor: colors.black,
  },
  deviceName: { fontWeight: '700', fontSize: 15 },
  deviceDetail: { color: 'rgba(255,255,255,0.7)', marginTop: 8, fontSize: 12 },
  sectionTitle: { fontSize: 18, fontWeight: '800', marginBottom: 12, marginTop: 8, color: colors.black },
  grid4: { flexDirection: 'row', flexWrap: 'wrap', gap: 10 },
  quickItem: { width: '47%', flexGrow: 1 },
  quickCard: { alignItems: 'center', paddingVertical: 16, paddingHorizontal: 12, ...shadowSm },
  quickIcon: { fontSize: 28, marginBottom: 8 },
  quickLabel: { fontWeight: '700', fontSize: 13, textAlign: 'center', color: colors.black },
});
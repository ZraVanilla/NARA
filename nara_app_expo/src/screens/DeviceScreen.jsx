import React, { useCallback, useEffect, useState } from 'react';
import {
  ScrollView,
  StyleSheet,
  Text,
  TextInput,
  View,
  ActivityIndicator,
} from 'react-native';
import { colors, border, shadow } from '../theme';
import { Card } from '../components/Card';
import { Button } from '../components/Button';
import { useRealtime } from '../hooks/useRealtime';
import * as api from '../api';

export default function DeviceScreen({ navigation }) {
  const [device, setDevice] = useState(null);
  const [loading, setLoading] = useState(true);
  const [pairCode, setPairCode] = useState('');
  const [pairResult, setPairResult] = useState('');
  const [pairLoading, setPairLoading] = useState(false);
  const [cmdLoading, setCmdLoading] = useState(null);

  const load = useCallback(async () => {
    try {
      const devices = await api.getDevices();
      const paired = devices.find((d) => d.is_paired);
      setDevice(paired || devices[0] || null);
    } catch {
      setDevice(null);
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    load();
  }, [load]);

  const onRealtime = useCallback((msg) => {
    if (msg.event === 'device_status') {
      setDevice((prev) => ({
        ...(prev || {}),
        status: msg.data?.status || prev?.status,
        mode: msg.data?.mode || prev?.mode,
      }));
    }
  }, []);

  useRealtime(onRealtime);

  const requestPairing = async () => {
    if (!device) return;
    setPairResult('');
    setPairLoading(true);
    try {
      await api.initiatePairing(device.id);
      setPairResult('Kode terkirim ke device. Lihat layar NARA, lalu masukkan kodenya di bawah.');
    } catch (e) {
      setPairResult(`Gagal: ${e.message}`);
    } finally {
      setPairLoading(false);
    }
  };

  const pair = async () => {
    setPairResult('');
    if (!pairCode.trim()) {
      setPairResult('Masukkan kode pairing');
      return;
    }
    setPairLoading(true);
    try {
      if (!device) throw new Error('Daftarkan device di server terlebih dahulu');
      await api.pairDevice(device.id, pairCode.trim());
      setPairResult('Pairing berhasil!');
      setPairCode('');
      load();
    } catch (e) {
      setPairResult(`Gagal: ${e.message}`);
    } finally {
      setPairLoading(false);
    }
  };

  const command = async (cmd) => {
    if (!device) return;
    setCmdLoading(cmd);
    try {
      await api.sendDeviceCommand(device.id, cmd);
    } catch (e) {
      setPairResult(`Gagal: ${e.message}`);
    } finally {
      setCmdLoading(null);
    }
  };

  const isOnline = device?.status === 'online';

  return (
    <ScrollView contentContainerStyle={styles.scroll} style={styles.safe}>
      {loading ? (
          <ActivityIndicator color={colors.blue} style={{ marginTop: 40 }} />
        ) : (
          <>
            <Card color={colors.black} style={styles.visualCard}>
              <View style={styles.avatar}>
                <Text style={styles.avatarText}>NARA</Text>
              </View>
              <Text style={styles.deviceName}>{device?.name || 'Tidak terhubung'}</Text>
              <Text style={styles.deviceType}>ESP32-S3 WROOM</Text>
              <View style={styles.infoBox}>
                <Text style={styles.infoText}>
                  Status:{' '}
                  <Text style={{ fontWeight: '800' }}>{device?.status || 'Offline'}</Text>
                </Text>
                <Text style={styles.infoText}>
                  Mode: <Text style={{ fontWeight: '800' }}>{device?.mode || '--'}</Text>
                </Text>
              </View>
            </Card>

            <Card style={styles.sectionCard}>
              <Text style={styles.sectionTitle}>Pairing</Text>
              <Text style={styles.sectionSub}>
                {device?.is_paired
                  ? 'Device terhubung ke akunmu'
                  : 'Hubungkan NARA Device dengan akunmu'}
              </Text>
              {!device?.is_paired ? (
                <Button
                  title={pairLoading ? 'Mengirim...' : 'Minta Kode Pairing'}
                  onPress={requestPairing}
                  disabled={pairLoading}
                />
              ) : null}
              <View style={styles.pairRow}>
                <TextInput
                  style={styles.pairInput}
                  placeholder="Kode pairing"
                  value={pairCode}
                  onChangeText={setPairCode}
                  keyboardType="number-pad"
                />
                <Button
                  title={pairLoading ? '...' : 'Pair'}
                  onPress={pair}
                  disabled={pairLoading}
                  style={styles.pairBtn}
                />
              </View>
              {pairResult ? (
                <Text style={[styles.pairResult, pairResult.startsWith('Gagal') && styles.pairResultErr]}>
                  {pairResult}
                </Text>
              ) : null}
            </Card>

            <Card style={styles.sectionCard}>
              <Text style={styles.sectionTitle}>Quick Actions</Text>
              <View style={styles.actions}>
                <Button
                  title={cmdLoading === 'get_status' ? '...' : 'Sync Now'}
                  onPress={() => command('get_status')}
                  disabled={!isOnline || !!cmdLoading}
                />
                <Button
                  title={cmdLoading === 'set_mode' ? '...' : 'Test Voice'}
                  variant="pink"
                  onPress={() => command('set_mode')}
                  disabled={!isOnline || !!cmdLoading}
                />
                <Button
                  title="Reboot"
                  variant="black"
                  onPress={() => command('reboot')}
                  disabled={!isOnline || !!cmdLoading}
                />
              </View>
            </Card>
          </>
        )}
    </ScrollView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  scroll: { padding: 20, paddingBottom: 40 },
  visualCard: { alignItems: 'center', marginBottom: 20, ...shadow },
  avatar: {
    width: 96,
    height: 96,
    borderRadius: 48,
    backgroundColor: colors.pink,
    borderWidth: 4,
    borderColor: colors.white,
    alignItems: 'center',
    justifyContent: 'center',
    marginBottom: 14,
  },
  avatarText: { color: colors.white, fontSize: 26, fontWeight: '800', letterSpacing: -1 },
  deviceName: { color: colors.white, fontSize: 22, fontWeight: '800' },
  deviceType: { color: 'rgba(255,255,255,0.7)', marginVertical: 6, fontSize: 13 },
  infoBox: {
    backgroundColor: colors.white,
    borderRadius: 8,
    padding: 14,
    width: '100%',
    marginTop: 10,
    borderWidth: 2,
    borderColor: colors.white,
  },
  infoText: { fontSize: 14, marginBottom: 6, color: colors.black },
  sectionCard: { marginBottom: 20, ...shadow },
  sectionTitle: { fontSize: 18, fontWeight: '800', color: colors.black },
  sectionSub: { fontSize: 14, opacity: 0.7, marginVertical: 8, color: colors.black },
  pairRow: { flexDirection: 'row', gap: 10, marginTop: 8 },
  pairInput: {
    flex: 1,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 8,
    paddingHorizontal: 12,
    fontSize: 15,
    color: colors.black,
  },
  pairBtn: { paddingHorizontal: 24 },
  pairResult: { marginTop: 10, color: colors.blue, fontWeight: '600', fontSize: 14 },
  pairResultErr: { color: colors.pink },
  actions: { gap: 12, marginTop: 16 },
});
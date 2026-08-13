import React, { useCallback, useEffect, useState } from 'react';
import {
  ScrollView,
  StyleSheet,
  Text,
  View,
  ActivityIndicator,
  Pressable,
  Modal,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow } from '../theme';
import { Card } from '../components/Card';
import { Button } from '../components/Button';
import { useAuth } from '../context/AuthContext';
import * as api from '../api';

const LEVELS = [
  'SD-5', 'SD-6',
  'SMP-7', 'SMP-8', 'SMP-9',
  'SMA-10', 'SMA-11', 'SMA-12',
  'SMK-10', 'SMK-11', 'SMK-12',
];

export default function ProfileScreen({ navigation }) {
  const { user, logout } = useAuth();
  const [profile, setProfile] = useState(null);
  const [levelModal, setLevelModal] = useState(false);
  const [selectedLevel, setSelectedLevel] = useState('');
  const [saving, setSaving] = useState(false);

  const load = useCallback(async () => {
    try {
      const p = await api.me();
      setProfile(p);
    } catch {
      setProfile(user);
    }
  }, [user]);

  useEffect(() => {
    load();
  }, [load]);

  const p = profile || user || {};
  const name = p.name || p.full_name || 'User';
  const initial = (name[0] || 'U').toUpperCase();

  const saveLevel = async () => {
    if (!selectedLevel) return;
    setSaving(true);
    try {
      await api.updateMe({ education_level: selectedLevel });
      setLevelModal(false);
      load();
    } catch (e) {
      // ignore
    } finally {
      setSaving(false);
    }
  };

  return (
    <SafeAreaView style={styles.safe} edges={['top']}>
      <ScrollView contentContainerStyle={styles.scroll}>
        <View style={styles.header}>
          <Text style={styles.title}>Profile</Text>
          <Text style={styles.sub}>Kelola informasi akunmu</Text>
        </View>

        <Card style={styles.profileCard}>
          <View style={styles.profileHeader}>
            <View style={styles.avatar}>
              <Text style={styles.avatarText}>{initial}</Text>
            </View>
            <View style={styles.nameBlock}>
              <Text style={styles.name}>{name}</Text>
              <Text style={styles.email}>{p.email || '--'}</Text>
            </View>
          </View>

          <View style={styles.details}>
            <View style={styles.detailRow}>
              <Text style={styles.detailLabel}>Nama</Text>
              <Text style={styles.detailValue}>{name}</Text>
            </View>
            <View style={styles.detailRow}>
              <Text style={styles.detailLabel}>Email</Text>
              <Text style={styles.detailValue}>{p.email || '--'}</Text>
            </View>
            <View style={styles.detailRow}>
              <Text style={styles.detailLabel}>Jenjang</Text>
              <Text style={styles.detailValue}>{p.education_level || '--'}</Text>
            </View>
          </View>

          <Button
            title="Ubah Jenjang"
            variant="black"
            onPress={() => {
              setSelectedLevel(p.education_level || '');
              setLevelModal(true);
            }}
            style={styles.editBtn}
          />
          <Button
            title="Keluar"
            variant="white"
            onPress={logout}
            style={[styles.editBtn, { marginTop: 12 }]}
          />
        </Card>
      </ScrollView>

      <Modal visible={levelModal} transparent animationType="fade">
        <View style={styles.modalOverlay}>
          <View style={styles.modalCard}>
            <Text style={styles.modalTitle}>Ubah Jenjang Pendidikan</Text>
            <Text style={styles.modalSub}>
              Pilih jenjang agar materi dan latihan sesuai.
            </Text>
            <View style={styles.levelGrid}>
              {LEVELS.map((lv) => (
                <Pressable
                  key={lv}
                  onPress={() => setSelectedLevel(lv)}
                  style={[
                    styles.levelPill,
                    selectedLevel === lv && { backgroundColor: colors.black },
                  ]}
                >
                  <Text
                    style={[
                      styles.levelPillText,
                      selectedLevel === lv && { color: colors.white },
                    ]}
                  >
                    {lv}
                  </Text>
                </Pressable>
              ))}
            </View>
            <Button
              title={saving ? 'Menyimpan...' : 'Simpan'}
              onPress={saveLevel}
              disabled={!selectedLevel || saving}
              style={{ marginTop: 16 }}
            />
            <Button
              title="Batal"
              variant="white"
              onPress={() => setLevelModal(false)}
              style={{ marginTop: 10 }}
            />
          </View>
        </View>
      </Modal>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  scroll: { padding: 20, paddingBottom: 40 },
  header: { marginBottom: 20 },
  title: { fontSize: 26, fontWeight: '800', color: colors.black },
  sub: { color: colors.muted, fontWeight: '500', marginTop: 4 },
  profileCard: { ...shadow },
  profileHeader: { flexDirection: 'row', alignItems: 'center', gap: 20, marginBottom: 24 },
  avatar: {
    width: 72,
    height: 72,
    borderRadius: 36,
    backgroundColor: colors.blue,
    borderWidth: border.width,
    borderColor: colors.black,
    alignItems: 'center',
    justifyContent: 'center',
  },
  avatarText: { color: colors.white, fontSize: 30, fontWeight: '800' },
  nameBlock: { flex: 1 },
  name: { fontSize: 22, fontWeight: '800', color: colors.black },
  email: { color: colors.muted, marginTop: 2 },
  details: { gap: 0, marginBottom: 24 },
  detailRow: {
    flexDirection: 'row',
    justifyContent: 'space-between',
    paddingVertical: 14,
    borderBottomWidth: 1,
    borderBottomColor: 'rgba(17,17,17,0.1)',
  },
  detailLabel: { color: colors.muted, fontWeight: '500' },
  detailValue: { color: colors.blue, fontWeight: '800' },
  editBtn: { marginTop: 0 },
  modalOverlay: {
    flex: 1,
    backgroundColor: 'rgba(0,0,0,0.5)',
    alignItems: 'center',
    justifyContent: 'center',
    padding: 24,
  },
  modalCard: {
    backgroundColor: colors.white,
    borderWidth: 3,
    borderColor: colors.black,
    borderRadius: 16,
    padding: 24,
    width: '100%',
    maxWidth: 420,
    ...shadow,
  },
  modalTitle: { fontSize: 20, fontWeight: '800', color: colors.black },
  modalSub: { fontSize: 14, opacity: 0.7, marginVertical: 10, color: colors.black },
  levelGrid: { flexDirection: 'row', flexWrap: 'wrap', gap: 8, marginTop: 8 },
  levelPill: {
    paddingHorizontal: 16,
    paddingVertical: 8,
    borderRadius: 20,
    borderWidth: border.width,
    borderColor: colors.black,
    backgroundColor: colors.white,
  },
  levelPillText: { fontWeight: '700', fontSize: 13, color: colors.black },
});
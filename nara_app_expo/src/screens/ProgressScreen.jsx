import React, { useCallback, useEffect, useState } from 'react';
import {
  ScrollView,
  StyleSheet,
  Text,
  View,
  ActivityIndicator,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow } from '../theme';
import { Card } from '../components/Card';
import * as api from '../api';

export default function ProgressScreen({ navigation }) {
  const [progress, setProgress] = useState(null);
  const [loading, setLoading] = useState(true);

  const load = useCallback(async () => {
    try {
      const p = await api.getProgress();
      setProgress(p);
    } catch {
      setProgress(null);
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    load();
  }, [load]);

  if (loading) {
    return (
      <SafeAreaView style={[styles.safe, styles.center]}>
        <ActivityIndicator color={colors.blue} size="large" />
      </SafeAreaView>
    );
  }

  const pct = progress?.total_materials
    ? Math.round((progress.completed / progress.total_materials) * 100)
    : 0;
  const subjects = progress?.subject_progress || progress?.subjects || {};
  const barColors = [colors.blue, colors.pink, colors.black];

  return (
    <ScrollView contentContainerStyle={styles.scroll} style={styles.safe}>
      <View style={styles.grid2}>
        <Card style={styles.summaryCard}>
          <Text style={styles.sectionLabel}>Progres Keseluruhan</Text>
          <Text style={styles.bigBlue}>{pct}%</Text>
          <Text style={styles.subText}>
            {progress?.completed || 0} materi selesai
          </Text>
        </Card>
        <Card color={colors.pink} style={styles.summaryCard}>
          <Text style={[styles.sectionLabel, { color: colors.white }]}>
            Streak Belajar
          </Text>
          <Text style={styles.bigWhite}>{progress?.streak || 0}</Text>
          <Text style={styles.whiteSub}>hari berturut-turut</Text>
        </Card>
      </View>

      <Card style={styles.masteryCard}>
        <Text style={styles.sectionLabel}>Penguasaan Materi</Text>
        {Object.keys(subjects).length === 0 ? (
          <Text style={styles.subText}>Belum ada data mata pelajaran.</Text>
        ) : (
          Object.entries(subjects).map(([name, val], i) => {
            const spct = val?.total ? Math.round((val.completed / val.total) * 100) : 0;
            return (
              <View key={name} style={styles.statRow}>
                <View style={styles.statHeader}>
                  <Text style={styles.statName}>{name}</Text>
                  <Text style={styles.statPct}>{spct}%</Text>
                </View>
                <View style={styles.statTrack}>
                  <View
                    style={[
                      styles.statFill,
                      {
                        width: `${spct}%`,
                        backgroundColor: barColors[i % barColors.length],
                      },
                    ]}
                  />
                </View>
              </View>
            );
          })
        )}
      </Card>
    </ScrollView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  center: { alignItems: 'center', justifyContent: 'center' },
  scroll: { padding: 20, paddingBottom: 40 },
  grid2: { flexDirection: 'row', gap: 16, marginBottom: 24 },
  summaryCard: { flex: 1, ...shadow },
  sectionLabel: { fontSize: 16, fontWeight: '800', color: colors.black },
  bigBlue: { fontSize: 44, fontWeight: '800', color: colors.blue, marginVertical: 8 },
  bigWhite: { fontSize: 44, fontWeight: '800', color: colors.white, marginVertical: 8 },
  subText: { color: colors.muted, marginTop: 4 },
  whiteSub: { color: 'rgba(255,255,255,0.9)', marginTop: 4 },
  masteryCard: { ...shadow },
  statRow: { marginBottom: 16 },
  statHeader: { flexDirection: 'row', justifyContent: 'space-between', marginBottom: 8 },
  statName: { fontWeight: '600', color: colors.black },
  statPct: { fontWeight: '700', color: colors.black },
  statTrack: {
    height: 16,
    backgroundColor: colors.white,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 8,
    overflow: 'hidden',
  },
  statFill: { height: '100%' },
});
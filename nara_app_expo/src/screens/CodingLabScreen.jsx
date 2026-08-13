import React, { useEffect, useState } from 'react';
import {
  ScrollView,
  StyleSheet,
  Text,
  TextInput,
  View,
  ActivityIndicator,
  Pressable,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow, shadowSm } from '../theme';
import { Card, Badge } from '../components/Card';
import { Button } from '../components/Button';
import * as api from '../api';

export default function CodingLabScreen({ navigation }) {
  const [exercises, setExercises] = useState([]);
  const [selectedId, setSelectedId] = useState(null);
  const [code, setCode] = useState('');
  const [loading, setLoading] = useState(true);
  const [running, setRunning] = useState(false);
  const [output, setOutput] = useState(null); // { status, output, error, analysis, score }

  useEffect(() => {
    api
      .getCodingExercises()
      .then((items) => setExercises(items || []))
      .catch(() => setExercises([]))
      .finally(() => setLoading(false));
  }, []);

  const select = (id) => {
    const ex = exercises.find((e) => e.id == id);
    if (!ex) return;
    setSelectedId(id);
    setCode(ex.starter_code || '# Tulis kode di sini\n');
    setOutput(null);
  };

  const run = async () => {
    setRunning(true);
    setOutput({ status: 'running' });
    try {
      const result = await api.submitCoding(selectedId, code);
      setOutput({
        status: result.status || 'ok',
        output: result.output || result.stdout || '(tidak ada output)',
        error: result.error_message || null,
        analysis: result.analysis || null,
        score: result.score,
      });
    } catch (e) {
      setOutput({ status: 'error', output: null, error: e.message });
    } finally {
      setRunning(false);
    }
  };

  const submit = async () => {
    if (!selectedId) {
      setOutput({ status: 'error', error: 'Pilih latihan terlebih dahulu' });
      return;
    }
    setRunning(true);
    try {
      const result = await api.submitCoding(selectedId, code);
      setOutput({
        status: result.status || 'Submitted',
        output: result.output || result.stdout || '(tidak ada output)',
        error: result.error_message || null,
        analysis: result.analysis || null,
        score: result.score,
      });
    } catch (e) {
      setOutput({ status: 'error', error: e.message });
    } finally {
      setRunning(false);
    }
  };

  const ex = exercises.find((e) => e.id == selectedId);

  return (
    <SafeAreaView style={styles.safe} edges={['top']}>
      <ScrollView contentContainerStyle={styles.scroll}>
        <View style={styles.header}>
          <View style={{ flex: 1 }}>
            <Text style={styles.title}>Coding Lab</Text>
            <Text style={styles.sub}>Tulis kode, jalankan, dapatkan analisis AI</Text>
          </View>
        </View>

        <View style={styles.exerciseRow}>
          {exercises.map((e) => (
            <Pressable key={e.id} onPress={() => select(e.id)}>
              <View style={[styles.exercisePill, selectedId == e.id && styles.exercisePillActive]}>
                <Text
                  style={[
                    styles.exercisePillText,
                    selectedId == e.id && styles.exercisePillTextActive,
                  ]}
                >
                  {e.title}
                </Text>
              </View>
            </Pressable>
          ))}
          {!loading && exercises.length === 0 && (
            <Text style={styles.emptySmall}>Belum ada latihan coding.</Text>
          )}
        </View>

        {loading ? (
          <ActivityIndicator color={colors.blue} style={{ marginTop: 40 }} />
        ) : ex ? (
          <>
            <Card style={styles.questionCard}>
              <Text style={styles.questionText}>{ex.description || ex.title}</Text>
              {ex.test_cases ? (
                <Text style={styles.testCases}>Test cases: {ex.test_cases}</Text>
              ) : null}
            </Card>

            <Text style={styles.sectionLabel}>Code Editor</Text>
            <TextInput
              style={styles.codeEditor}
              value={code}
              onChangeText={setCode}
              multiline
              autoCapitalize="none"
              autoCorrect={false}
              spellCheck={false}
              placeholder="# Tulis kode Python di sini..."
              placeholderTextColor="rgba(255,255,255,0.3)"
            />

            <View style={styles.buttonRow}>
              <Button
                title={running ? 'Menjalankan...' : 'Run Code'}
                variant="black"
                onPress={run}
                disabled={running || !selectedId}
                style={styles.flexBtn}
              />
              <Button
                title="Submit"
                onPress={submit}
                disabled={running}
                style={styles.flexBtn}
              />
            </View>

            {output && (
              <>
                <Text style={styles.sectionLabel}>Output</Text>
                <View style={styles.previewFrame}>
                  {output.status === 'running' ? (
                    <Text style={styles.previewMuted}>Menjalankan...</Text>
                  ) : output.error ? (
                    <Text style={styles.previewError}>{output.error}</Text>
                  ) : (
                    <>
                      <Text style={styles.previewOk}>
                        {output.status} {output.score != null ? `· Score: ${output.score}` : ''}
                      </Text>
                      <Text style={styles.previewOutput}>{output.output}</Text>
                    </>
                  )}
                </View>
                {output.analysis ? (
                  <View style={styles.analysisBox}>
                    <Text style={styles.analysisTitle}>AI Code Analysis</Text>
                    <Text style={styles.analysisContent}>{output.analysis}</Text>
                  </View>
                ) : null}
              </>
            )}
          </>
        ) : (
          <Text style={styles.empty}>Pilih latihan coding untuk memulai.</Text>
        )}
      </ScrollView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  scroll: { padding: 20, paddingBottom: 40 },
  header: { flexDirection: 'row', alignItems: 'center', marginBottom: 16 },
  title: { fontSize: 26, fontWeight: '800', color: colors.black },
  sub: { color: colors.muted, fontWeight: '500', marginTop: 4 },
  exerciseRow: { flexDirection: 'row', flexWrap: 'wrap', gap: 10, marginBottom: 16 },
  exercisePill: {
    paddingHorizontal: 16,
    paddingVertical: 8,
    borderRadius: 20,
    borderWidth: border.width,
    borderColor: colors.black,
    backgroundColor: colors.white,
  },
  exercisePillActive: { backgroundColor: colors.black },
  exercisePillText: { fontWeight: '600', fontSize: 14, color: colors.black },
  exercisePillTextActive: { color: colors.white },
  emptySmall: { color: colors.muted },
  empty: { color: colors.muted, textAlign: 'center', padding: 40 },
  questionCard: { marginBottom: 20, ...shadowSm },
  questionText: { fontSize: 16, fontWeight: '600', color: colors.black, marginBottom: 8 },
  testCases: { fontSize: 13, opacity: 0.7, color: colors.black },
  sectionLabel: { fontSize: 18, fontWeight: '700', color: colors.black, marginBottom: 12 },
  codeEditor: {
    minHeight: 220,
    backgroundColor: colors.black,
    color: colors.white,
    borderRadius: 12,
    padding: 16,
    fontSize: 14,
    fontFamily: 'monospace',
    borderWidth: border.width,
    borderColor: colors.black,
    textAlignVertical: 'top',
    lineHeight: 22,
  },
  buttonRow: { flexDirection: 'row', gap: 10, marginVertical: 16 },
  flexBtn: { flex: 1 },
  previewFrame: {
    backgroundColor: colors.white,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    padding: 16,
    minHeight: 90,
  },
  previewMuted: { opacity: 0.5, color: colors.black },
  previewOk: { color: colors.blue, fontWeight: '700', marginBottom: 8 },
  previewOutput: { color: colors.black, fontFamily: 'monospace', fontSize: 13 },
  previewError: { color: colors.pink, fontFamily: 'monospace' },
  analysisBox: {
    backgroundColor: colors.pink,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    padding: 16,
    marginTop: 20,
  },
  analysisTitle: { color: colors.white, fontWeight: '800', fontSize: 16, marginBottom: 8 },
  analysisContent: { color: colors.white, fontSize: 14, lineHeight: 20 },
});
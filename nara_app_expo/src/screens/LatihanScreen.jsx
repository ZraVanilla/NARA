import React, { useEffect, useRef, useState } from 'react';
import {
  ScrollView,
  StyleSheet,
  Text,
  TextInput,
  View,
  Pressable,
  ActivityIndicator,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow, shadowSm } from '../theme';
import { Button } from '../components/Button';
import { useAuth } from '../context/AuthContext';
import * as api from '../api';

function formatAnswerText(q, answer) {
  if (answer === null || answer === undefined) return '';
  const s = String(answer).trim();
  if (!s) return '';
  if (q && q.question_type === 'multiple_choice' && q.options && !Array.isArray(q.options)) {
    const key = s.toUpperCase();
    if (q.options[key]) return `${key}. ${q.options[key]}`;
    const lower = s.toLowerCase();
    const found = Object.keys(q.options).find(
      (k) => String(q.options[k]).trim().toLowerCase() === lower,
    );
    if (found) return `${found}. ${q.options[found]}`;
  }
  if (q && q.question_type === 'true_false') {
    if (s.toLowerCase() === 'true') return 'Benar';
    if (s.toLowerCase() === 'false') return 'Salah';
  }
  if (q && q.question_type === 'drag_word') {
    return s
      .split('|')
      .map((w) => w.trim())
      .filter(Boolean)
      .join(' → ');
  }
  return answer;
}

function shuffleArray(arr) {
  const a = arr.slice();
  for (let i = a.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [a[i], a[j]] = [a[j], a[i]];
  }
  return a;
}

export default function LatihanScreen({ navigation }) {
  const { user } = useAuth();
  const [state, setState] = useState({
    questions: [],
    currentIdx: 0,
    answers: [],
    sessionId: null,
  });
  const [loading, setLoading] = useState(true);
  const [submitting, setSubmitting] = useState(false);
  const [result, setResult] = useState(null);
  const [selected, setSelected] = useState(null);
  const [shortAnswer, setShortAnswer] = useState('');
  const [dragState, setDragState] = useState(null);
  const [videos, setVideos] = useState({});
  const questionsRef = useRef([]);

  const q = state.questions[state.currentIdx];
  const options = Array.isArray(q?.options)
    ? q.options
    : Object.values(q?.options || {});

  const start = async () => {
    setLoading(true);
    setResult(null);
    setState({ questions: [], currentIdx: 0, answers: [], sessionId: null });
    setSelected(null);
    setShortAnswer('');
    setDragState(null);
    try {
      const resp = await api.startPractice({
        educationLevel: user?.education_level || 'SD',
        difficulty: 'medium',
        questionCount: 10,
      });
      const questions = resp.questions || [];
      if (!questions.length) throw new Error('Belum ada soal latihan tersedia.');
      questionsRef.current = questions;
      setState({
        questions,
        currentIdx: 0,
        answers: [],
        sessionId: resp.sessionId,
      });
    } catch (e) {
      setResult({ error: e.message });
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    start();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const submitAnswer = (value) => {
    if (!q) return;
    const answers = [...state.answers, { question_id: q.id, answer: value }];
    setState((s) => ({ ...s, answers }));
    const nextIdx = state.currentIdx + 1;
    if (nextIdx >= state.questions.length) {
      setSubmitting(true);
      api
        .submitPractice(state.sessionId, answers)
        .then((res) => {
          setResult(res);
          loadVideos(res, questionsRef.current);
        })
        .catch((e) => setResult({ error: e.message }))
        .finally(() => setSubmitting(false));
    } else {
      setState((s) => ({ ...s, currentIdx: nextIdx }));
      setSelected(null);
      setShortAnswer('');
      setDragState(null);
    }
  };

  const loadVideos = async (res, questions) => {
    const wrong = (res.answers || []).filter((a) => !a.is_correct);
    const vids = {};
    for (const a of wrong) {
      try {
        const qq = questions.find((x) => x.id === a.question_id);
        const topic = qq?.question_text || a.question_text || '';
        const yr = await api.searchYoutube(topic, user?.education_level || 'SD');
        const first = (yr?.items || [])[0];
        if (first) vids[a.question_id] = first;
      } catch {
        // skip
      }
    }
    setVideos(vids);
  };

  const renderQuestion = () => {
    if (!q) return null;
    const qText = q.question_text || q.question || q.text || q.title;
    const type = q.question_type;

    if (type === 'true_false') {
      return ['true', 'false'].map((opt) => (
        <Pressable
          key={opt}
          onPress={() => {
            setSelected(opt);
            submitAnswer(opt);
          }}
          style={[styles.optionBtn, selected === opt && styles.optionSelected]}
        >
          <Text style={[styles.optionText, selected === opt && styles.optionSelectedText]}>
            {opt === 'true' ? 'Benar' : 'Salah'}
          </Text>
        </Pressable>
      ));
    }

    if (type === 'short_answer') {
      return (
        <>
          <TextInput
            style={styles.shortInput}
            placeholder="Tulis jawaban kamu..."
            value={shortAnswer}
            onChangeText={setShortAnswer}
          />
          <Button
            title="Kirim Jawaban"
            onPress={() => shortAnswer.trim() && submitAnswer(shortAnswer.trim())}
          />
        </>
      );
    }

    if (type === 'drag_word') {
      return renderDragWord();
    }

    // multiple_choice
    const mcKeys = Array.isArray(q.options)
      ? options.map((_, i) => String.fromCharCode(65 + i))
      : Object.keys(q.options || {});
    return options.map((opt, i) => {
      const key = Array.isArray(q.options) ? mcKeys[i] : null;
      const value = key || opt;
      return (
        <Pressable
          key={i}
          onPress={() => {
            setSelected(value);
            submitAnswer(value);
          }}
          style={[styles.optionBtn, selected === value && styles.optionSelected]}
        >
          <Text style={[styles.optionText, selected === value && styles.optionSelectedText]}>
            {Array.isArray(q.options) ? `${mcKeys[i]}. ${opt}` : opt}
          </Text>
        </Pressable>
      );
    });
  };

  const renderDragWord = () => {
    const words = (q.options && q.options.words) || [];
    const slots = words.map((w, i) => dragState?.[i] || '');
    const bank = dragState
      ? words.filter((w) => !dragState.includes(w))
      : shuffleArray(words);
    const allFilled = words.length > 0 && slots.every(Boolean);

    const place = (word) => {
      const cur = dragState || Array(words.length).fill('');
      const emptyIdx = cur.findIndex((s) => !s);
      if (emptyIdx === -1) return;
      const next = [...cur];
      next[emptyIdx] = word;
      setDragState(next);
      if (next.filter(Boolean).length === words.length) {
        const ans = next.join('|');
        setSelected(ans);
        submitAnswer(ans);
      }
    };

    const remove = (idx) => {
      if (!dragState) return;
      const next = [...dragState];
      next[idx] = '';
      setDragState(next);
    };

    return (
      <>
        <Text style={styles.dragHint}>
          Susun potongan berikut ke urutan yang benar (ketuk untuk menempatkan).
        </Text>
        <View style={styles.dragSlots}>
          {slots.map((w, i) => (
            <Pressable key={i} style={[styles.dragSlot, w && styles.dragSlotFilled]} onPress={() => w && remove(i)}>
              <Text style={[styles.dragSlotText, w && styles.dragSlotTextFilled]}>{w}</Text>
            </Pressable>
          ))}
        </View>
        <View style={styles.dragBank}>
          {bank.map((w, i) => (
            <Pressable
              key={`${w}-${i}`}
              style={styles.dragChip}
              onPress={() => place(w)}
            >
              <Text style={styles.dragChipText}>{w}</Text>
            </Pressable>
          ))}
        </View>
        {allFilled && <Text style={styles.dragDone}>✓ Terkunci</Text>}
      </>
    );
  };

  const renderResult = () => {
    if (result?.error) {
      return (
        <SafeAreaView style={styles.safe}>
          <View style={styles.resultCard}>
            <Text style={styles.resultError}>{result.error}</Text>
            <Button title="Coba Lagi" variant="pink" onPress={start} />
          </View>
        </SafeAreaView>
      );
    }
    const wrong = (result?.answers || []).filter((a) => !a.is_correct);
    const total = state.answers.length;
    return (
      <ScrollView contentContainerStyle={styles.scroll} style={styles.safe}>
        <View style={styles.resultHeader}>
          <Text style={styles.resultTitle}>Latihan Selesai!</Text>
          <Text style={styles.resultSub}>
            Kamu menjawab {total} dari {state.questions.length} soal.
          </Text>
          <View style={styles.scoreBox}>
            <Text style={styles.scoreValue}>{result?.total_score ?? '--'}</Text>
            <Text style={styles.scoreMax}>/{result?.max_score ?? '--'}</Text>
            <Text style={styles.scorePct}>({result?.percentage ?? '--'}%)</Text>
          </View>
          <Button title="Ulangi" variant="pink" onPress={start} />
        </View>

        {wrong.length > 0 ? (
          <View style={styles.discussSection}>
            <Text style={styles.discussTitle}>
              Pembahasan Jawaban yang Salah ({wrong.length})
            </Text>
            {wrong.map((a, idx) => {
              const num = (result.answers || []).indexOf(a) + 1;
              const qq = questionsRef.current.find((x) => x.id === a.question_id);
              const vid = videos[a.question_id];
              return (
                <View key={idx} style={styles.discussCard}>
                  <Text style={styles.discussNum}>SOAL {num}</Text>
                  <Text style={styles.discussQuestion}>
                    {a.question_text || qq?.question_text}
                  </Text>
                  <Text style={styles.discussRow}>
                    Jawabanmu:{' '}
                    <Text style={styles.answerWrong}>
                      {formatAnswerText(qq, a.user_answer)}
                    </Text>
                  </Text>
                  <Text style={styles.discussRow}>
                    Jawaban benar:{' '}
                    <Text style={styles.answerCorrect}>
                      {formatAnswerText(qq, a.correct_answer)}
                    </Text>
                  </Text>
                  {a.explanation ? (
                    <Text style={styles.discussExpl}>{a.explanation}</Text>
                  ) : null}
                  {vid ? (
                    <View style={styles.videoSlot}>
                      <Text style={styles.videoLabel}>▶ Video Penjelasan</Text>
                      <Text style={styles.videoTitle}>{vid.title}</Text>
                      <Text style={styles.videoChannel}>
                        {vid.channel} · buka di browser
                      </Text>
                    </View>
                  ) : null}
                </View>
              );
            })}
          </View>
        ) : (
          <Text style={styles.allCorrect}>Semua jawaban benar! Kerja bagus! 🎉</Text>
        )}
      </ScrollView>
    );
  };

  if (loading) {
    return (
      <SafeAreaView style={[styles.safe, styles.center]}>
        <ActivityIndicator color={colors.blue} size="large" />
        <Text style={styles.loadingText}>Mempersiapkan latihan...</Text>
      </SafeAreaView>
    );
  }

  if (result) return renderResult();

  if (!q) {
    return (
      <SafeAreaView style={[styles.safe, styles.center]}>
        <Text style={styles.emptyText}>Belum ada soal tersedia.</Text>
      </SafeAreaView>
    );
  }

  return (
    <SafeAreaView style={styles.safe} edges={['top']}>
      <ScrollView contentContainerStyle={styles.scroll}>
        <View style={styles.questionCard}>
          <Text style={styles.questionCounter}>
            Soal {state.currentIdx + 1} dari {state.questions.length}
          </Text>
          <Text style={styles.questionText}>
            {q.question_text || q.question || q.text || q.title}
          </Text>
          <View style={styles.options}>{renderQuestion()}</View>
          {submitting && <ActivityIndicator color={colors.pink} style={{ marginTop: 16 }} />}
        </View>
      </ScrollView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  center: { alignItems: 'center', justifyContent: 'center' },
  loadingText: { color: colors.muted, marginTop: 16 },
  emptyText: { color: colors.muted },
  scroll: { padding: 20, paddingBottom: 40 },
  questionCard: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 16,
    padding: 20,
    backgroundColor: colors.white,
    ...shadow,
  },
  questionCounter: { fontSize: 14, fontWeight: '700', color: colors.muted, marginBottom: 12 },
  questionText: { fontSize: 18, fontWeight: '600', color: colors.black, marginBottom: 24 },
  options: { gap: 4 },
  optionBtn: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 8,
    padding: 16,
    marginBottom: 12,
    backgroundColor: colors.white,
  },
  optionSelected: { backgroundColor: colors.blue, borderColor: colors.black },
  optionText: { fontSize: 15, fontWeight: '600', color: colors.black },
  optionSelectedText: { color: colors.white },
  shortInput: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 8,
    paddingVertical: 14,
    paddingHorizontal: 16,
    fontSize: 15,
    marginBottom: 12,
    color: colors.black,
  },
  dragHint: { fontSize: 13, fontWeight: '600', opacity: 0.7, marginBottom: 12, color: colors.black },
  dragSlots: { flexDirection: 'row', flexWrap: 'wrap', gap: 12, marginBottom: 20 },
  dragSlot: {
    minWidth: 90,
    minHeight: 44,
    padding: 10,
    borderWidth: 2,
    borderStyle: 'dashed',
    borderColor: colors.black,
    borderRadius: 8,
    alignItems: 'center',
    justifyContent: 'center',
    backgroundColor: 'rgba(77,124,254,0.06)',
  },
  dragSlotFilled: {
    borderStyle: 'solid',
    backgroundColor: colors.blue,
  },
  dragSlotText: { fontWeight: '600', color: colors.muted, textAlign: 'center' },
  dragSlotTextFilled: { color: colors.white },
  dragBank: { flexDirection: 'row', flexWrap: 'wrap', gap: 10 },
  dragChip: {
    padding: 10,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 8,
    backgroundColor: colors.white,
    ...shadowSm,
  },
  dragChipText: { fontWeight: '600', fontSize: 14, color: colors.black },
  dragDone: { marginTop: 16, fontWeight: '700', color: colors.blue },
  resultCard: {
    margin: 20,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 16,
    padding: 32,
    alignItems: 'center',
  },
  resultError: { color: colors.pink, fontSize: 16, fontWeight: '600', textAlign: 'center', marginBottom: 20 },
  resultHeader: { alignItems: 'center', marginBottom: 24 },
  resultTitle: { fontSize: 26, fontWeight: '800', color: colors.blue, marginBottom: 8 },
  resultSub: { color: colors.muted, marginBottom: 8 },
  scoreBox: {
    backgroundColor: colors.black,
    borderRadius: 12,
    paddingHorizontal: 28,
    paddingVertical: 14,
    flexDirection: 'row',
    alignItems: 'baseline',
    marginVertical: 12,
  },
  scoreValue: { color: colors.white, fontSize: 36, fontWeight: '800' },
  scoreMax: { color: 'rgba(255,255,255,0.7)', fontSize: 18 },
  scorePct: { color: colors.pink, fontSize: 20, fontWeight: '700', marginLeft: 10 },
  discussSection: { marginTop: 8 },
  discussTitle: { fontSize: 20, fontWeight: '800', color: colors.black, marginBottom: 16 },
  discussCard: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    padding: 16,
    marginBottom: 14,
    backgroundColor: colors.white,
    ...shadowSm,
  },
  discussNum: {
    fontSize: 12,
    fontWeight: '800',
    letterSpacing: 1,
    color: colors.pink,
    marginBottom: 6,
  },
  discussQuestion: { fontWeight: '700', color: colors.black, marginBottom: 10 },
  discussRow: { fontSize: 14, color: colors.black, marginBottom: 6 },
  answerWrong: { fontWeight: '700', color: colors.pink, textDecorationLine: 'line-through' },
  answerCorrect: { fontWeight: '700', color: colors.blue },
  discussExpl: { fontSize: 14, opacity: 0.9, lineHeight: 20, marginTop: 6, color: colors.black },
  videoSlot: {
    marginTop: 12,
    borderWidth: 2,
    borderColor: colors.black,
    borderRadius: 8,
    padding: 12,
    backgroundColor: 'rgba(77,124,254,0.06)',
  },
  videoLabel: { fontSize: 13, fontWeight: '700', color: colors.black, marginBottom: 4 },
  videoTitle: { fontSize: 13, color: colors.blue, fontWeight: '700' },
  videoChannel: { fontSize: 12, color: colors.muted, marginTop: 2 },
  allCorrect: { marginTop: 16, fontWeight: '700', color: colors.blue, textAlign: 'center', fontSize: 18 },
});
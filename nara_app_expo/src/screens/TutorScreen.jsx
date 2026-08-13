import React, { useEffect, useRef, useState } from 'react';
import {
  KeyboardAvoidingView,
  Platform,
  ScrollView,
  StyleSheet,
  Text,
  TextInput,
  View,
  ActivityIndicator,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border } from '../theme';
import { Button } from '../components/Button';
import { useAuth } from '../context/AuthContext';
import * as api from '../api';

const PROMPTS = [
  'Jelaskan lebih sederhana',
  'Berikan contoh',
  'Berikan analogi',
  'Buat soal latihan',
];

export default function TutorScreen({ navigation }) {
  const { user } = useAuth();
  const [messages, setMessages] = useState([]);
  const [input, setInput] = useState('');
  const [convId, setConvId] = useState(null);
  const [sending, setSending] = useState(false);
  const scrollRef = useRef(null);

  const level = user?.education_level || 'SD';

  useEffect(() => {
    (async () => {
      try {
        const result = await api.startTutorConversation({ educationLevel: level, subject: 'informatika' });
        setConvId(result.conversation_id);
        setMessages([
          {
            role: 'nara',
            content:
              result.content ||
              'Halo! Aku NARA Tutor. Siap membantu kamu belajar KKA!',
          },
        ]);
      } catch {
        setMessages([
          {
            role: 'nara',
            content:
              'Halo! Aku NARA Tutor. (Server offline — gunakan mode lokal)',
          },
        ]);
      }
    })();
  }, [level]);

  const ensureConv = async () => {
    if (convId) return convId;
    const result = await api.startTutorConversation({
      educationLevel: level,
      subject: 'informatika',
    });
    setConvId(result.conversation_id);
    return result.conversation_id;
  };

  const send = async (textOverride) => {
    const text = (textOverride ?? input).trim();
    if (!text || sending) return;
    setInput('');
    setSending(true);
    setMessages((m) => [...m, { role: 'user', content: text }]);
    setMessages((m) => [...m, { role: 'loading' }]);
    try {
      const id = await ensureConv();
      const result = await api.sendTutorMessage(id, text);
      setMessages((m) => [
        ...m.slice(0, -1),
        { role: 'nara', content: result.content || '(tidak ada jawaban)' },
      ]);
    } catch {
      setMessages((m) => [
        ...m.slice(0, -1),
        { role: 'nara', content: 'Maaf, server AI sedang offline.' },
      ]);
    } finally {
      setSending(false);
    }
  };

  return (
    <SafeAreaView style={styles.safe} edges={['top']}>
      <View style={styles.header}>
        <Text style={styles.title}>NARA Tutor</Text>
        <Text style={styles.sub}>Asisten belajar AI pribadimu</Text>
      </View>

      <KeyboardAvoidingView
        behavior={Platform.OS === 'ios' ? 'padding' : undefined}
        style={styles.flex}
      >
        <ScrollView
          ref={scrollRef}
          style={styles.messagesScroll}
          contentContainerStyle={styles.messages}
          onContentSizeChange={() => scrollRef.current?.scrollToEnd({ animated: true })}
        >
          {messages.map((m, i) => {
            if (m.role === 'loading') {
              return (
                <View key={i} style={[styles.message, styles.naraMsg]}>
                  <ActivityIndicator color={colors.white} />
                </View>
              );
            }
            const isUser = m.role === 'user';
            return (
              <View
                key={i}
                style={[
                  styles.message,
                  isUser ? styles.userMsg : styles.naraMsg,
                ]}
              >
                <Text style={styles.messageText}>{m.content}</Text>
              </View>
            );
          })}
        </ScrollView>

        <View style={styles.promptRow}>
          {PROMPTS.map((p) => (
            <Text
              key={p}
              style={styles.promptPill}
              onPress={() => send(p)}
            >
              {p}
            </Text>
          ))}
        </View>

        <View style={styles.chatInput}>
          <TextInput
            style={styles.input}
            placeholder="Ketik pesan..."
            placeholderTextColor={colors.mutedLight}
            value={input}
            onChangeText={setInput}
            onSubmitEditing={() => send()}
            returnKeyType="send"
            editable={!sending}
          />
          <Button
            title="Kirim"
            variant="pink"
            onPress={() => send()}
            disabled={!input.trim() || sending}
            style={styles.sendBtn}
          />
        </View>
      </KeyboardAvoidingView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  flex: { flex: 1 },
  header: { padding: 20, paddingBottom: 12 },
  title: { fontSize: 26, fontWeight: '800', color: colors.black },
  sub: { color: colors.muted, fontWeight: '500', marginTop: 4 },
  messagesScroll: { flex: 1 },
  messages: { padding: 20, paddingTop: 8 },
  message: {
    maxWidth: '82%',
    padding: 14,
    borderRadius: 12,
    marginBottom: 14,
    borderWidth: border.width,
    borderColor: colors.black,
  },
  naraMsg: {
    backgroundColor: colors.pink,
    borderBottomLeftRadius: 2,
    alignSelf: 'flex-start',
  },
  userMsg: {
    backgroundColor: colors.blue,
    borderBottomRightRadius: 2,
    alignSelf: 'flex-end',
  },
  messageText: { color: colors.white, fontSize: 15, lineHeight: 22 },
  promptRow: { flexDirection: 'row', flexWrap: 'wrap', gap: 8, paddingHorizontal: 16, marginBottom: 8 },
  promptPill: {
    backgroundColor: colors.pink,
    color: colors.white,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 20,
    paddingHorizontal: 14,
    paddingVertical: 8,
    fontSize: 13,
    fontWeight: '700',
    overflow: 'hidden',
  },
  chatInput: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 10,
    padding: 14,
    borderTopWidth: border.width,
    borderTopColor: colors.black,
    backgroundColor: colors.white,
  },
  input: {
    flex: 1,
    fontSize: 16,
    color: colors.black,
  },
  sendBtn: { paddingHorizontal: 20 },
});
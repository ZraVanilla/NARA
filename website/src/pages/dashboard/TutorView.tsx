import { useEffect, useRef, useState } from 'react';
import {
  Camera,
  Loader2,
  MessageSquarePlus,
  Mic,
  MicOff,
  Send,
  Sparkles,
  Volume2,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import type { ChatMessage, ConversationListItem, User, VoiceOption } from '../../types/nara';

interface TutorViewProps {
  user: User;
  prefillPrompt?: string;
  onClearPrefill?: () => void;
}

const QUICK_PROMPTS = [
  'Jelaskan apa itu algoritma dengan contoh sehari-hari',
  'Apa bedanya perulangan for dan while di Python?',
  'Bagaimana cara kerja Kecerdasan Artifisial (AI)?',
];

export function TutorView({ user, prefillPrompt, onClearPrefill }: TutorViewProps) {
  const [conversations, setConversations] = useState<ConversationListItem[]>([]);
  const [activeConvId, setActiveConvId] = useState<number | null>(null);
  const [messages, setMessages] = useState<ChatMessage[]>([]);
  const [input, setInput] = useState('');
  const [sending, setSending] = useState(false);
  const [error, setError] = useState('');

  // Voice & TTS
  const [voices, setVoices] = useState<VoiceOption[]>([]);
  const [selectedVoice, setSelectedVoice] = useState('kore');
  const [listening, setListening] = useState(false);
  const [speakingIdx, setSpeakingIdx] = useState<number | null>(null);
  const fileInputRef = useRef<HTMLInputElement | null>(null);
  const bottomRef = useRef<HTMLDivElement | null>(null);

  useEffect(() => {
    naraApi
      .listConversations()
      .then((res) => setConversations(res.items || []))
      .catch(() => {});
    naraApi
      .listVoices()
      .then((list) => {
        setVoices(list);
        if (list.length > 0) setSelectedVoice(list[0].id);
      })
      .catch(() => {});
  }, []);

  useEffect(() => {
    if (prefillPrompt) {
      setInput(prefillPrompt);
      onClearPrefill?.();
    }
  }, [prefillPrompt, onClearPrefill]);

  useEffect(() => {
    bottomRef.current?.scrollIntoView({ behavior: 'smooth' });
  }, [messages, sending]);

  async function openConversation(id: number) {
    setError('');
    try {
      const detail = await naraApi.getConversation(id);
      setActiveConvId(id);
      setMessages(detail.messages || []);
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal memuat riwayat percakapan.');
    }
  }

  function startNewChat() {
    setActiveConvId(null);
    setMessages([]);
    setError('');
  }

  async function handleSend(textToSend?: string) {
    const text = (textToSend ?? input).trim();
    if (!text || sending) return;
    setError('');
    setSending(true);
    setInput('');

    setMessages((prev) => [...prev, { role: 'user', content: text }]);

    try {
      let convId = activeConvId;
      if (convId == null) {
        const created = await naraApi.createConversation({
          education_level: user.education_level || 'SD',
          subject: 'informatika',
          title: text.slice(0, 48),
        });
        convId = created.conversation_id;
        setActiveConvId(convId);
        naraApi
          .listConversations()
          .then((res) => setConversations(res.items || []))
          .catch(() => {});
      }

      const reply = await naraApi.sendTutorMessage(convId, text);
      setMessages((prev) => [...prev, { role: 'assistant', content: reply.content }]);
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal menghubungi AI Tutor.');
    } finally {
      setSending(false);
    }
  }

  async function handleSpeak(text: string, idx: number) {
    setSpeakingIdx(idx);
    try {
      const blob = await naraApi.textToSpeech(text, selectedVoice);
      const url = URL.createObjectURL(blob);
      const audio = new Audio(url);
      audio.onended = () => {
        URL.revokeObjectURL(url);
        setSpeakingIdx(null);
      };
      audio.onerror = () => {
        URL.revokeObjectURL(url);
        setSpeakingIdx(null);
      };
      await audio.play();
    } catch {
      // Fallback to browser SpeechSynthesis
      if ('speechSynthesis' in window) {
        window.speechSynthesis.cancel();
        const utter = new SpeechSynthesisUtterance(text);
        utter.lang = 'id-ID';
        utter.onend = () => setSpeakingIdx(null);
        window.speechSynthesis.speak(utter);
      } else {
        setSpeakingIdx(null);
      }
    }
  }

  function handleVoiceInput() {
    const SR =
      (window as unknown as { SpeechRecognition?: new () => any; webkitSpeechRecognition?: new () => any })
        .SpeechRecognition ||
      (window as unknown as { webkitSpeechRecognition?: new () => any }).webkitSpeechRecognition;
    if (!SR) {
      setError('Browser ini belum mendukung pengenalan suara (Web Speech API).');
      return;
    }
    const rec = new SR();
    rec.lang = 'id-ID';
    rec.interimResults = false;
    rec.onstart = () => setListening(true);
    rec.onend = () => setListening(false);
    rec.onerror = () => setListening(false);
    rec.onresult = (ev: { results?: ArrayLike<ArrayLike<{ transcript: string }>> }) => {
      const transcript = ev.results?.[0]?.[0]?.transcript;
      if (transcript) {
        setInput((prev) => (prev ? `${prev} ${transcript}` : transcript));
      }
    };
    rec.start();
  }

  async function handleVisionUpload(e: React.ChangeEvent<HTMLInputElement>) {
    const file = e.target.files?.[0];
    if (!file) return;
    e.target.value = '';
    setSending(true);
    setError('');
    const promptText = input.trim() || 'Tolong jelaskan isi gambar atau soal ini dengan singkat.';
    setMessages((prev) => [...prev, { role: 'user', content: `[Foto diunggah] ${promptText}` }]);
    setInput('');

    try {
      const base64 = await new Promise<string>((resolve, reject) => {
        const reader = new FileReader();
        reader.onload = () => {
          const s = String(reader.result || '');
          resolve(s.includes(',') ? s.split(',')[1] : s);
        };
        reader.onerror = reject;
        reader.readAsDataURL(file);
      });
      const res = await naraApi.analyzeVision({
        image: base64,
        prompt: promptText,
        education_level: user.education_level || 'SD',
      });
      setMessages((prev) => [...prev, { role: 'assistant', content: res.reply }]);
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal menganalisa gambar.');
    } finally {
      setSending(false);
    }
  }

  return (
    <div className="grid h-[calc(100vh-8.5rem)] min-h-[540px] gap-4 lg:grid-cols-12">
      {/* Left: Conversation History */}
      <div className="hidden flex-col rounded-3xl border border-slate-200 bg-white p-4 shadow-sm lg:col-span-3 lg:flex">
        <button
          type="button"
          onClick={startNewChat}
          className="mb-3 flex w-full items-center justify-center gap-2 rounded-xl bg-blue-600 py-2.5 text-xs font-bold text-white transition hover:bg-blue-700"
        >
          <MessageSquarePlus className="h-4 w-4" />
          Obrolan Baru
        </button>

        <div className="flex-1 space-y-1.5 overflow-y-auto">
          {conversations.length === 0 ? (
            <p className="py-8 text-center text-xs text-slate-400">Belum ada riwayat chat.</p>
          ) : (
            conversations.map((c) => (
              <button
                key={c.id}
                type="button"
                onClick={() => openConversation(c.id)}
                className={`w-full truncate rounded-xl px-3 py-2.5 text-left text-xs font-semibold transition ${
                  activeConvId === c.id
                    ? 'bg-blue-50 text-blue-700'
                    : 'text-slate-600 hover:bg-slate-50'
                }`}
              >
                {c.title || `Percakapan #${c.id}`}
              </button>
            ))
          )}
        </div>

        {voices.length > 0 && (
          <div className="mt-3 border-t border-slate-100 pt-3">
            <label className="mb-1 block text-[11px] font-bold text-slate-500">Suara AI (TTS)</label>
            <select
              value={selectedVoice}
              onChange={(e) => setSelectedVoice(e.target.value)}
              className="w-full rounded-lg border border-slate-200 bg-slate-50 px-2.5 py-1.5 text-xs outline-none"
            >
              {voices.map((v) => (
                <option key={v.id} value={v.id}>
                  {v.name} {v.provider ? `(${v.provider})` : ''}
                </option>
              ))}
            </select>
          </div>
        )}
      </div>

      {/* Right: Chat Window */}
      <div className="flex flex-col overflow-hidden rounded-3xl border border-slate-200 bg-white shadow-sm lg:col-span-9">
        <div className="flex items-center justify-between border-b border-slate-100 px-5 py-3.5">
          <div className="flex items-center gap-2.5">
            <div className="flex h-9 w-9 items-center justify-center rounded-xl bg-blue-50 text-blue-600">
              <Sparkles className="h-5 w-5" />
            </div>
            <div>
              <h2 className="text-sm font-extrabold text-slate-900">NARA AI Tutor</h2>
              <p className="text-[11px] text-slate-500">
                Chat, Voice bahasa Indonesia, &amp; Vision untuk level {user.education_level || 'SD'}
              </p>
            </div>
          </div>
          <button
            type="button"
            onClick={startNewChat}
            className="rounded-lg border border-slate-200 px-2.5 py-1.5 text-xs font-bold text-slate-600 hover:bg-slate-50 lg:hidden"
          >
            Chat Baru
          </button>
        </div>

        {error && (
          <div className="mx-5 mt-3 rounded-xl border border-rose-200 bg-rose-50 px-3.5 py-2 text-xs font-medium text-rose-700">
            {error}
          </div>
        )}

        <div className="flex-1 space-y-4 overflow-y-auto p-5">
          {messages.length === 0 ? (
            <div className="flex h-full flex-col items-center justify-center text-center">
              <div className="mb-3 flex h-12 w-12 items-center justify-center rounded-2xl bg-blue-50 text-blue-600">
                <Sparkles className="h-6 w-6" />
              </div>
              <h3 className="text-base font-extrabold text-slate-900">
                Mau tanya materi apa hari ini?
              </h3>
              <p className="mt-1 max-w-md text-xs text-slate-500">
                Ketik pertanyaan, gunakan tombol mikrofon untuk bicara langsung, atau unggah foto soal.
              </p>
              <div className="mt-5 flex flex-wrap justify-center gap-2">
                {QUICK_PROMPTS.map((p) => (
                  <button
                    key={p}
                    type="button"
                    onClick={() => handleSend(p)}
                    className="rounded-full border border-slate-200 bg-slate-50 px-3.5 py-2 text-xs font-semibold text-slate-700 transition hover:border-blue-300 hover:bg-blue-50 hover:text-blue-700"
                  >
                    {p}
                  </button>
                ))}
              </div>
            </div>
          ) : (
            messages.map((m, idx) => (
              <div
                key={idx}
                className={`flex ${m.role === 'user' ? 'justify-end' : 'justify-start'}`}
              >
                <div
                  className={`max-w-[82%] rounded-2xl px-4 py-3 text-sm leading-relaxed ${
                    m.role === 'user'
                      ? 'bg-blue-600 text-white'
                      : 'border border-slate-200 bg-slate-50 text-slate-800'
                  }`}
                >
                  <div className="whitespace-pre-wrap">{m.content}</div>
                  {m.role === 'assistant' && (
                    <button
                      type="button"
                      onClick={() => handleSpeak(m.content, idx)}
                      className="mt-2 inline-flex items-center gap-1 rounded-lg bg-white px-2 py-1 text-[11px] font-bold text-slate-600 shadow-xs hover:text-blue-600"
                    >
                      <Volume2 className={`h-3.5 w-3.5 ${speakingIdx === idx ? 'animate-pulse text-blue-600' : ''}`} />
                      {speakingIdx === idx ? 'Memutar...' : 'Dengarkan'}
                    </button>
                  )}
                </div>
              </div>
            ))
          )}

          {sending && (
            <div className="flex justify-start">
              <div className="inline-flex items-center gap-2 rounded-2xl border border-slate-200 bg-slate-50 px-4 py-3 text-xs font-semibold text-slate-500">
                <Loader2 className="h-3.5 w-3.5 animate-spin text-blue-600" />
                NARA sedang berpikir...
              </div>
            </div>
          )}
          <div ref={bottomRef} />
        </div>

        {/* Input Composer */}
        <form
          onSubmit={(e) => {
            e.preventDefault();
            handleSend();
          }}
          className="flex items-center gap-2 border-t border-slate-100 bg-slate-50/60 p-3.5"
        >
          <input
            ref={fileInputRef}
            type="file"
            accept="image/*"
            onChange={handleVisionUpload}
            className="hidden"
          />
          <button
            type="button"
            title="Unggah foto soal / rangkaian"
            onClick={() => fileInputRef.current?.click()}
            className="rounded-xl border border-slate-200 bg-white p-2.5 text-slate-600 transition hover:border-blue-300 hover:text-blue-600"
          >
            <Camera className="h-4 w-4" />
          </button>
          <button
            type="button"
            title="Bicara dengan mikrofon"
            onClick={handleVoiceInput}
            className={`rounded-xl border p-2.5 transition ${
              listening
                ? 'border-rose-500 bg-rose-50 text-rose-600 animate-pulse'
                : 'border-slate-200 bg-white text-slate-600 hover:border-blue-300 hover:text-blue-600'
            }`}
          >
            {listening ? <MicOff className="h-4 w-4" /> : <Mic className="h-4 w-4" />}
          </button>

          <input
            type="text"
            value={input}
            onChange={(e) => setInput(e.target.value)}
            placeholder="Tulis pertanyaanmu untuk NARA AI Tutor..."
            className="flex-1 rounded-xl border border-slate-200 bg-white px-3.5 py-2.5 text-sm outline-none focus:border-blue-500"
          />

          <button
            type="submit"
            disabled={!input.trim() || sending}
            className="inline-flex items-center gap-1.5 rounded-xl bg-blue-600 px-4 py-2.5 text-xs font-bold text-white transition hover:bg-blue-700 disabled:opacity-50"
          >
            <Send className="h-4 w-4" />
            Kirim
          </button>
        </form>
      </div>
    </div>
  );
}

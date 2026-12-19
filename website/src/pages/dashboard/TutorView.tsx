import { useEffect, useRef, useState } from 'react';
import {
  Camera,
  History,
  Loader2,
  MessageSquarePlus,
  Mic,
  MicOff,
  PhoneCall,
  PhoneOff,
  Send,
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
  const [historyOpen, setHistoryOpen] = useState(false);

  // Voice & TTS + Hands-Free Voice Companion
  const [voices, setVoices] = useState<VoiceOption[]>([]);
  const [selectedVoice, setSelectedVoice] = useState('kore');
  const [listening, setListening] = useState(false);
  const [speakingIdx, setSpeakingIdx] = useState<number | null>(null);
  const [voiceBuddy, setVoiceBuddy] = useState(false);
  const [buddyStatus, setBuddyStatus] = useState<'idle' | 'listening' | 'thinking' | 'speaking'>('idle');
  const voiceBuddyRef = useRef(false);
  const recRef = useRef<any>(null);
  const audioRef = useRef<HTMLAudioElement | null>(null);
  const fileInputRef = useRef<HTMLInputElement | null>(null);
  const logRef = useRef<HTMLDivElement | null>(null);

  function stopVoiceBuddy() {
    voiceBuddyRef.current = false;
    setVoiceBuddy(false);
    setBuddyStatus('idle');
    setListening(false);
    try {
      recRef.current?.stop?.();
    } catch {
      /* ignore */
    }
    recRef.current = null;
    if (audioRef.current) {
      audioRef.current.pause();
      audioRef.current = null;
    }
    if ('speechSynthesis' in window) {
      window.speechSynthesis.cancel();
    }
    setSpeakingIdx(null);
  }

  useEffect(() => {
    return () => stopVoiceBuddy();
  }, []);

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
    const log = logRef.current;
    if (log) log.scrollTo({ top: log.scrollHeight, behavior: window.matchMedia('(prefers-reduced-motion: reduce)').matches ? 'instant' : 'smooth' });
  }, [messages, sending]);

  async function openConversation(id: number) {
    setError('');
    try {
      const detail = await naraApi.getConversation(id);
      setActiveConvId(id);
      setMessages(detail.messages || []);
      setHistoryOpen(false);
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal memuat riwayat percakapan.');
    }
  }

  function startNewChat() {
    setActiveConvId(null);
    setMessages([]);
    setError('');
  }

  async function playReplyAudio(text: string): Promise<void> {
    try {
      const blob = await naraApi.textToSpeech(text, selectedVoice);
      const url = URL.createObjectURL(blob);
      await new Promise<void>((resolve) => {
        const audio = new Audio(url);
        audioRef.current = audio;
        const done = () => {
          URL.revokeObjectURL(url);
          if (audioRef.current === audio) audioRef.current = null;
          resolve();
        };
        audio.onended = done;
        audio.onerror = done;
        audio.play().catch(done);
      });
    } catch {
      if ('speechSynthesis' in window) {
        await new Promise<void>((resolve) => {
          window.speechSynthesis.cancel();
          const utter = new SpeechSynthesisUtterance(text);
          utter.lang = 'id-ID';
          utter.onend = () => resolve();
          utter.onerror = () => resolve();
          window.speechSynthesis.speak(utter);
        });
      }
    }
  }

  function listenNextBuddyTurn() {
    if (!voiceBuddyRef.current) return;
    const SR =
      (window as unknown as { SpeechRecognition?: new () => any; webkitSpeechRecognition?: new () => any })
        .SpeechRecognition ||
      (window as unknown as { webkitSpeechRecognition?: new () => any }).webkitSpeechRecognition;
    if (!SR) {
      setError('Browser ini belum mendukung mode Teman Ngobrol (Web Speech API).');
      stopVoiceBuddy();
      return;
    }
    const rec = new SR();
    recRef.current = rec;
    rec.lang = 'id-ID';
    rec.interimResults = false;
    rec.onstart = () => {
      setListening(true);
      setBuddyStatus('listening');
    };
    rec.onend = () => {
      setListening(false);
    };
    rec.onerror = (ev: { error?: string }) => {
      setListening(false);
      if (ev?.error === 'not-allowed' || ev?.error === 'service-not-allowed') {
        setError('Izin mikrofon ditolak. Aktifkan izin mic di browser untuk mode Teman Ngobrol.');
        stopVoiceBuddy();
      } else if (voiceBuddyRef.current) {
        setBuddyStatus('idle');
      }
    };
    rec.onresult = (ev: { results?: ArrayLike<ArrayLike<{ transcript: string }>> }) => {
      const transcript = ev.results?.[0]?.[0]?.transcript?.trim();
      if (transcript && voiceBuddyRef.current) {
        void handleSend(transcript, true);
      }
    };
    rec.start();
  }

  function toggleVoiceBuddy() {
    if (voiceBuddyRef.current) {
      stopVoiceBuddy();
      return;
    }
    setError('');
    voiceBuddyRef.current = true;
    setVoiceBuddy(true);
    listenNextBuddyTurn();
  }

  async function handleSend(textToSend?: string, fromVoiceBuddy = false) {
    const text = (textToSend ?? input).trim();
    if (!text || sending) return;
    setError('');
    setSending(true);
    setInput('');
    if (fromVoiceBuddy) setBuddyStatus('thinking');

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

      if (fromVoiceBuddy && voiceBuddyRef.current) {
        setBuddyStatus('speaking');
        await playReplyAudio(reply.content);
        if (voiceBuddyRef.current) {
          window.setTimeout(() => {
            if (voiceBuddyRef.current) listenNextBuddyTurn();
          }, 350);
        }
      }
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal menghubungi AI Tutor.');
      if (fromVoiceBuddy) setBuddyStatus('idle');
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

  const voiceLabels = {
    idle: 'Siap. Ketuk Bicara lagi untuk melanjutkan.',
    listening: 'Mendengarkan. Silakan bicara.',
    thinking: 'NARA sedang menyiapkan jawaban.',
    speaking: 'NARA sedang berbicara.',
  };

  return (
    <div className="dash-tutor-layout">
      <div className="dash-tutor-mobile-tools">
        <button type="button" className="dash-secondary" aria-controls="tutor-history" aria-expanded={historyOpen} onClick={() => setHistoryOpen((open) => !open)}><History size={16} aria-hidden="true" /> Riwayat</button>
        <button type="button" className="dash-secondary" onClick={() => { startNewChat(); setHistoryOpen(false); }}><MessageSquarePlus size={16} aria-hidden="true" /> Obrolan baru</button>
      </div>
      <aside className="dash-paper dash-tutor-history" id="tutor-history" data-open={historyOpen} aria-labelledby="tutor-history-title">
        <div><h2 id="tutor-history-title">Percakapan</h2>
          <button type="button" className="dash-secondary dash-tutor-new" onClick={startNewChat}><MessageSquarePlus size={17} aria-hidden="true" /> Obrolan baru</button>
        </div>
        <div className="dash-chat-list">
          {conversations.length ? conversations.map((conversation) => <button key={conversation.id} type="button" aria-current={activeConvId === conversation.id ? 'true' : undefined} onClick={() => openConversation(conversation.id)}>{conversation.title || `Percakapan #${conversation.id}`}</button>) : <p>Belum ada percakapan.</p>}
        </div>
        {voices.length > 0 && <label className="dash-voice-select">Suara NARA
          <select value={selectedVoice} onChange={(event) => setSelectedVoice(event.target.value)}>
            {voices.map((voice) => <option key={voice.id} value={voice.id}>{voice.name}{voice.provider ? ` (${voice.provider})` : ''}</option>)}
          </select>
        </label>}
      </aside>

      <section className="dash-chat" aria-labelledby="tutor-title">
        <header className="dash-chat-header">
          <img src="/nara-mascot-v2.webp" alt="" width="650" height="650" />
          <div><h1 id="tutor-title">Tutor AI NARA</h1><p>Tanya lewat teks, suara, atau foto.</p></div>
          <button type="button" className="dash-secondary" aria-pressed={voiceBuddy} onClick={toggleVoiceBuddy}>
            {voiceBuddy ? <PhoneOff size={16} aria-hidden="true" /> : <PhoneCall size={16} aria-hidden="true" />} {voiceBuddy ? 'Hentikan obrolan' : 'Teman Ngobrol'}
          </button>
        </header>
        {voiceBuddy && <div className="dash-chat-voice">
          <span role="status">{voiceLabels[buddyStatus]}</span>
          {buddyStatus === 'idle' && <button type="button" className="dash-secondary" onClick={listenNextBuddyTurn}>Bicara lagi</button>}
        </div>}
        {error && <p className="dash-notice-error dash-chat-error" role="alert">{error}</p>}
        <div className="dash-chat-log" role="log" aria-label="Pesan Tutor AI" ref={logRef}>
          {messages.length === 0 && <div className="dash-chat-empty">
            <h2>Mau belajar apa hari ini?</h2>
            <div className="dash-chat-prompts">
              {QUICK_PROMPTS.map((prompt) => <button key={prompt} type="button" className="dash-secondary" disabled={sending} onClick={() => handleSend(prompt)}>{prompt}</button>)}
            </div>
          </div>}
          {messages.map((message, index) => <div key={index} className="dash-chat-message" data-role={message.role}>
            <div>{message.content}</div>
            {message.role === 'assistant' && <button type="button" className="dash-text-action" onClick={() => handleSpeak(message.content, index)}><Volume2 size={16} aria-hidden="true" /> {speakingIdx === index ? 'Memutar…' : 'Dengarkan'}</button>}
          </div>)}
          {sending && <p className="dash-chat-pending" role="status"><Loader2 size={16} className="motion-safe:animate-spin" aria-hidden="true" /> NARA sedang menyiapkan jawaban…</p>}
        </div>
        <form className="dash-chat-form" onSubmit={(event) => { event.preventDefault(); handleSend(); }}>
          <input ref={fileInputRef} type="file" accept="image/*" onChange={handleVisionUpload} hidden />
          <div className="dash-action-row dash-chat-input-tools">
            <button type="button" className="dash-secondary" aria-label="Unggah foto soal atau rangkaian" onClick={() => fileInputRef.current?.click()}><Camera size={18} aria-hidden="true" /></button>
            <button type="button" className="dash-secondary" aria-label="Bicara dengan mikrofon" aria-pressed={listening} onClick={handleVoiceInput}>{listening ? <MicOff size={18} aria-hidden="true" /> : <Mic size={18} aria-hidden="true" />}</button>
          </div>
          <input className="dash-answer-input" type="text" aria-label="Pertanyaan untuk Tutor AI" value={input} onChange={(event) => setInput(event.target.value)} placeholder="Tulis pertanyaanmu…" />
          <button type="submit" className="dash-primary" disabled={!input.trim() || sending}><Send size={16} aria-hidden="true" /> Kirim</button>
        </form>
      </section>
    </div>
  );
}

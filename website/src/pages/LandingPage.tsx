import { useState } from 'react';
import { motion } from 'motion/react';
import {
  ArrowRight,
  BookOpen,
  CheckCircle2,
  Code2,
  Cpu,
  Flame,
  Gamepad2,
  Mic,
  Sparkles,
  Trophy,
  Wifi,
  Youtube,
  Zap,
} from 'lucide-react';
import type { User } from '../types/nara';

interface LandingPageProps {
  user: User | null;
  onGoAuth: (mode?: 'login' | 'register') => void;
  onGoDashboard: () => void;
}

type ConsoleModeId = 'learning' | 'practice' | 'voice' | 'coding';

const CONSOLE_MODES: Record<
  ConsoleModeId,
  {
    label: string;
    badge: string;
    screenTitle: string;
    screenBody: string;
    screenFooter: string;
    accent: string;
    pillBg: string;
  }
> = {
  learning: {
    label: 'Belajar',
    badge: 'MODE BELAJAR',
    screenTitle: 'Bab 2: Berpikir Komputasional',
    screenBody: 'Pecah masalah besar menjadi langkah kecil (dekomposisi) sebelum menulis kode.',
    screenFooter: 'A: Lanjut  •  B: Kembali  •  +25 XP',
    accent: 'text-blue-600',
    pillBg: 'bg-blue-100 text-blue-800 border-blue-900',
  },
  practice: {
    label: 'Latihan',
    badge: 'KUIS ADAPTIF',
    screenTitle: 'Soal 3/5 • Skor 80%',
    screenBody: 'Manakah struktur perulangan di Python untuk mengulang blok kode 5 kali?',
    screenFooter: 'A) for i in range(5)  •  B) if i == 5',
    accent: 'text-emerald-600',
    pillBg: 'bg-emerald-100 text-emerald-800 border-emerald-900',
  },
  voice: {
    label: 'Voice AI',
    badge: 'AI TUTOR SUARA',
    screenTitle: 'Mendengarkan suaramu...',
    screenBody: '"NARA, jelaskan bedanya Machine Learning dan pemrograman biasa dong!"',
    screenFooter: 'Mic INMP441 Aktif  •  Gemini Voice',
    accent: 'text-rose-600',
    pillBg: 'bg-rose-100 text-rose-800 border-rose-900',
  },
  coding: {
    label: 'Coding Lab',
    badge: 'CODING LAB',
    screenTitle: 'Tantangan: Sensor Cahaya',
    screenBody: 'if light < 30: led.on()  # Lulus 4/4 Test Case!',
    screenFooter: 'AI Code Doctor: Tidak ada bug  •  +30 XP',
    accent: 'text-amber-600',
    pillBg: 'bg-amber-100 text-amber-900 border-amber-900',
  },
};

const FEATURES = [
  {
    title: '65 Materi Kurikulum KKA',
    desc: 'Materi resmi SD kelas 1 sampai SMK kelas 12, ringkas dan tersinkron langsung ke layar konsol.',
    icon: BookOpen,
    cardBg: 'bg-[#EEF4FF]',
    iconBg: 'bg-[#1E56F0] text-white',
    tag: 'SD 1 – SMK 12',
  },
  {
    title: 'Latihan + Video YouTube',
    desc: 'Setiap jawaban salah langsung dapat pembahasan singkat dan rekomendasi video YouTube otomatis.',
    icon: Youtube,
    cardBg: 'bg-[#ECFDF5]',
    iconBg: 'bg-emerald-500 text-white',
    tag: '285+ Soal',
  },
  {
    title: 'Voice & Vision AI Tutor',
    desc: 'Tanya pelajaran pakai suara bahasa Indonesia atau unggah foto soal biar dibantu langkah demi langkah.',
    icon: Mic,
    cardBg: 'bg-[#FFF1F5]',
    iconBg: 'bg-rose-500 text-white',
    tag: 'Suara & Kamera',
  },
  {
    title: 'Coding Lab & Gamifikasi XP',
    desc: 'Jalankan kode di browser, kumpulkan XP, jaga Streak harian, dan buka lencana pencapaian.',
    icon: Code2,
    cardBg: 'bg-[#FFFBEB]',
    iconBg: 'bg-amber-400 text-slate-950',
    tag: 'XP • Streak • Badge',
  },
];

const LEVELS = [
  {
    id: 'SD',
    label: 'SD (Kelas 1–6)',
    color: 'bg-amber-300',
    summary: 'Belajar logika, berpikir komputasional, pengenalan mesin cerdas, dan etika digital lewat contoh seru.',
    topics: ['Berpikir Komputasional', 'Mengenal Mesin Cerdas', 'Klasifikasi & Data', 'Keamanan Digital'],
  },
  {
    id: 'SMP',
    label: 'SMP (Kelas 7–9)',
    color: 'bg-emerald-300',
    summary: 'Mulai menyusun algoritma, pengolahan data sederhana, kreasi konten digital, hingga mengenali deepfake.',
    topics: ['Algoritma & Flowchart', 'Literasi Data', 'Etika & Risiko AI', 'Pengenalan Python'],
  },
  {
    id: 'SMA',
    label: 'SMA (Kelas 10–12)',
    color: 'bg-sky-300',
    summary: 'Pemrograman Python OOP, data encoding, dasar Machine Learning & NLP, hingga rekayasa model AI.',
    topics: ['Python & OOP', 'Data Encoding', 'Machine Learning & NLP', 'Rekayasa Model AI'],
  },
  {
    id: 'SMK',
    label: 'SMK (Kelas 10–12)',
    color: 'bg-rose-300',
    summary: 'Fokus praktik vokasi: kolaborasi perangkat AI industri, rekayasa prompt, dan pemrograman aplikasi AI.',
    topics: ['Kolaborasi Perangkat AI', 'Rekayasa Prompt', 'Aplikasi Python AI', 'Proyek IoT + AI'],
  },
] as const;

export function LandingPage({ user, onGoAuth, onGoDashboard }: LandingPageProps) {
  const [activeMode, setActiveMode] = useState<ConsoleModeId>('learning');
  const [selectedLevel, setSelectedLevel] = useState<(typeof LEVELS)[number]['id']>('SD');

  const mode = CONSOLE_MODES[activeMode];
  const currentLevel = LEVELS.find((l) => l.id === selectedLevel) || LEVELS[0];

  return (
    <div
      className="min-h-screen bg-[#FFFDF7] text-slate-950 selection:bg-[#1E56F0] selection:text-white"
      style={{
        backgroundImage: 'radial-gradient(rgba(15, 23, 42, 0.08) 1px, transparent 1px)',
        backgroundSize: '26px 26px',
      }}
    >
      {/* ===================== 1. TACTILE STICKY NAVBAR ===================== */}
      <header className="sticky top-0 z-50 border-b-2 border-slate-950 bg-[#FFFDF7]/95 backdrop-blur-md">
        <div className="mx-auto flex h-16 max-w-6xl items-center justify-between px-4 sm:px-6">
          <a href="#top" className="flex items-center gap-2.5">
            <img src="/nara-logo-blue.png" alt="NARA" className="h-7 w-auto" />
            <span className="hidden rounded-full border-2 border-slate-950 bg-amber-300 px-2.5 py-0.5 text-[10px] font-extrabold uppercase tracking-wide sm:inline-block">
              Koding &amp; AI
            </span>
          </a>

          <nav className="hidden items-center gap-6 text-sm font-bold text-slate-800 md:flex">
            <a href="#fitur" className="transition hover:text-[#1E56F0]">
              Fitur
            </a>
            <a href="#jenjang" className="transition hover:text-[#1E56F0]">
              Jenjang SD–SMK
            </a>
            <a href="#konsol" className="transition hover:text-[#1E56F0]">
              Konsol Fisik
            </a>
          </nav>

          <div className="flex items-center gap-2.5">
            {user ? (
              <button
                type="button"
                onClick={onGoDashboard}
                className="inline-flex items-center gap-1.5 rounded-xl border-2 border-slate-950 bg-[#1E56F0] px-4 py-2 text-xs font-extrabold text-white shadow-[3px_3px_0_#0F172A] transition hover:-translate-y-0.5 hover:bg-blue-700 active:translate-y-0"
              >
                Buka Dashboard
                <ArrowRight className="h-3.5 w-3.5" />
              </button>
            ) : (
              <>
                <button
                  type="button"
                  onClick={() => onGoAuth('login')}
                  className="rounded-xl border-2 border-slate-950 bg-white px-4 py-2 text-xs font-extrabold text-slate-900 shadow-[3px_3px_0_#0F172A] transition hover:-translate-y-0.5 active:translate-y-0"
                >
                  Masuk
                </button>
                <button
                  type="button"
                  onClick={() => onGoAuth('register')}
                  className="rounded-xl border-2 border-slate-950 bg-[#1E56F0] px-4 py-2 text-xs font-extrabold text-white shadow-[3px_3px_0_#0F172A] transition hover:-translate-y-0.5 hover:bg-blue-700 active:translate-y-0"
                >
                  Mulai Gratis
                </button>
              </>
            )}
          </div>
        </div>
      </header>

      {/* ===================== 2. PLAYFUL TACTILE HERO ===================== */}
      <section id="top" className="mx-auto max-w-6xl px-4 pb-16 pt-12 sm:px-6 sm:pt-16">
        <div className="grid items-center gap-10 lg:grid-cols-12">
          {/* Left Copy */}
          <motion.div
            initial={{ opacity: 0, y: 14 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ duration: 0.4 }}
            className="lg:col-span-6"
          >
            <div className="mb-4 inline-flex items-center gap-2 rounded-full border-2 border-slate-950 bg-white px-3.5 py-1.5 text-xs font-extrabold text-slate-900 shadow-[3px_3px_0_#0F172A]">
              <Sparkles className="h-3.5 w-3.5 text-[#1E56F0]" />
              <span>Kurikulum Nasional KKA • SD 1 sampai SMK 12</span>
            </div>

            <h1 className="text-4xl font-black leading-[1.12] tracking-tight text-slate-950 sm:text-5xl">
              Belajar Koding &amp; AI Jadi{' '}
              <span className="inline-block rounded-xl border-2 border-slate-950 bg-amber-300 px-2.5 py-0.5 text-slate-950 shadow-[4px_4px_0_#0F172A]">
                Seru &amp; Interaktif
              </span>
            </h1>

            <p className="mt-5 max-w-xl text-base leading-relaxed text-slate-700">
              <strong>NARA</strong> menggabungkan portal web interaktif, AI Tutor suara bahasa
              Indonesia, Coding Lab, dan konsol fisik <strong>ESP32-S3</strong> dalam satu ekosistem
              belajar yang ramah untuk semua jenjang.
            </p>

            <div className="mt-7 flex flex-wrap items-center gap-3">
              <button
                type="button"
                onClick={() => (user ? onGoDashboard() : onGoAuth('register'))}
                className="inline-flex items-center gap-2 rounded-2xl border-2 border-slate-950 bg-[#1E56F0] px-6 py-3.5 text-sm font-extrabold text-white shadow-[5px_5px_0_#0F172A] transition hover:-translate-y-0.5 hover:bg-blue-700 active:translate-y-0"
              >
                {user ? 'Lanjut ke Dashboard' : 'Mulai Belajar Gratis'}
                <ArrowRight className="h-4 w-4" />
              </button>
              <a
                href="#fitur"
                className="inline-flex items-center gap-2 rounded-2xl border-2 border-slate-950 bg-white px-5 py-3.5 text-sm font-extrabold text-slate-900 shadow-[5px_5px_0_#0F172A] transition hover:-translate-y-0.5 active:translate-y-0"
              >
                Lihat Fitur Utama
              </a>
            </div>

            {/* Compact Tactile Stats */}
            <div className="mt-8 flex flex-wrap gap-3">
              {[
                { icon: BookOpen, text: '65 Materi Aktif', bg: 'bg-blue-100' },
                { icon: Flame, text: 'XP, Streak & Badge', bg: 'bg-amber-100' },
                { icon: Cpu, text: 'Sinkron Konsol ESP32-S3', bg: 'bg-emerald-100' },
              ].map((stat) => {
                const Icon = stat.icon;
                return (
                  <div
                    key={stat.text}
                    className={`inline-flex items-center gap-2 rounded-xl border-2 border-slate-950 px-3 py-1.5 text-xs font-extrabold text-slate-900 ${stat.bg}`}
                  >
                    <Icon className="h-3.5 w-3.5" />
                    <span>{stat.text}</span>
                  </div>
                );
              })}
            </div>
          </motion.div>

          {/* Right: Interactive Tactile Console Preview */}
          <motion.div
            id="konsol"
            initial={{ opacity: 0, y: 16 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ duration: 0.45, delay: 0.08 }}
            className="lg:col-span-6"
          >
            <div className="rounded-[28px] border-2 border-slate-950 bg-[#1E56F0] p-4 shadow-[8px_8px_0_#0F172A] sm:p-5">
              {/* Top Console Bar */}
              <div className="mb-3 flex items-center justify-between text-xs font-extrabold text-white">
                <span className="inline-flex items-center gap-1.5">
                  <Gamepad2 className="h-4 w-4 text-amber-300" />
                  KONSOL NARA • ILI9488 4.0&quot;
                </span>
                <span className="inline-flex items-center gap-1.5 rounded-full border border-white/30 bg-white/15 px-2.5 py-0.5 text-[11px]">
                  <Wifi className="h-3 w-3 text-emerald-300" />
                  MQTT Online
                </span>
              </div>

              {/* Interactive LCD Screen */}
              <div className="rounded-2xl border-2 border-slate-950 bg-[#FFFDF7] p-5 text-slate-900 shadow-inner">
                <div className="mb-3 flex items-center justify-between gap-2">
                  <span
                    className={`rounded-lg border px-2.5 py-0.5 font-mono text-[10px] font-extrabold ${mode.pillBg}`}
                  >
                    {mode.badge}
                  </span>
                  <span className="font-mono text-[11px] font-bold text-slate-400">480×320 TFT</span>
                </div>

                <h2 className={`text-lg font-black ${mode.accent}`}>{mode.screenTitle}</h2>
                <p className="mt-2 min-h-[48px] text-sm font-medium leading-relaxed text-slate-700">
                  {mode.screenBody}
                </p>

                <div className="mt-4 flex items-center justify-between border-t-2 border-dashed border-slate-200 pt-3 font-mono text-[11px] font-bold text-slate-500">
                  <span>{mode.screenFooter}</span>
                  <Trophy className="h-4 w-4 text-amber-500" />
                </div>
              </div>

              {/* Interactive Mode Buttons (like Console Gamepad) */}
              <div className="mt-4">
                <p className="mb-2 text-[11px] font-bold text-blue-100">
                  Klik mode di bawah untuk mencoba tampilan konsol:
                </p>
                <div className="grid grid-cols-2 gap-2 sm:grid-cols-4">
                  {(Object.keys(CONSOLE_MODES) as ConsoleModeId[]).map((key) => {
                    const isActive = activeMode === key;
                    return (
                      <button
                        key={key}
                        type="button"
                        onClick={() => setActiveMode(key)}
                        className={`rounded-xl border-2 border-slate-950 px-3 py-2 text-xs font-extrabold transition ${
                          isActive
                            ? 'bg-amber-300 text-slate-950 shadow-[2px_2px_0_#0F172A]'
                            : 'bg-white text-slate-900 shadow-[3px_3px_0_#0F172A] hover:-translate-y-0.5'
                        }`}
                      >
                        {CONSOLE_MODES[key].label}
                      </button>
                    );
                  })}
                </div>
              </div>
            </div>
          </motion.div>
        </div>
      </section>

      {/* ===================== 3. FITUR UTAMA (2x2 TACTILE CARDS) ===================== */}
      <section id="fitur" className="mx-auto max-w-6xl px-4 py-12 sm:px-6">
        <div className="mb-8 flex flex-col justify-between gap-2 sm:flex-row sm:items-end">
          <div>
            <span className="inline-block rounded-lg border-2 border-slate-950 bg-emerald-300 px-2.5 py-0.5 text-[11px] font-extrabold uppercase">
              Fitur Utama
            </span>
            <h2 className="mt-2 text-2xl font-black tracking-tight text-slate-950 sm:text-3xl">
              Satu Tempat untuk Belajar, Latihan &amp; Praktik
            </h2>
          </div>
          <p className="max-w-md text-sm text-slate-600">
            Semua progres dari website dan konsol fisik otomatis menyatu di akun siswa.
          </p>
        </div>

        <div className="grid gap-4 md:grid-cols-2">
          {FEATURES.map((f) => {
            const Icon = f.icon;
            return (
              <div
                key={f.title}
                className={`rounded-3xl border-2 border-slate-950 p-6 shadow-[5px_5px_0_#0F172A] transition hover:-translate-y-0.5 ${f.cardBg}`}
              >
                <div className="flex items-start justify-between gap-4">
                  <div
                    className={`flex h-12 w-12 shrink-0 items-center justify-center rounded-2xl border-2 border-slate-950 shadow-[3px_3px_0_#0F172A] ${f.iconBg}`}
                  >
                    <Icon className="h-6 w-6" />
                  </div>
                  <span className="rounded-full border-2 border-slate-950 bg-white px-3 py-0.5 text-[11px] font-extrabold text-slate-800">
                    {f.tag}
                  </span>
                </div>
                <h3 className="mt-4 text-lg font-black text-slate-950">{f.title}</h3>
                <p className="mt-1.5 text-sm leading-relaxed text-slate-700">{f.desc}</p>
              </div>
            );
          })}
        </div>
      </section>

      {/* ===================== 4. JENJANG SD–SMK SWITCHER ===================== */}
      <section id="jenjang" className="mx-auto max-w-6xl px-4 py-12 sm:px-6">
        <div className="rounded-3xl border-2 border-slate-950 bg-white p-6 shadow-[6px_6px_0_#0F172A] sm:p-8">
          <div className="flex flex-col justify-between gap-4 md:flex-row md:items-center">
            <div>
              <h2 className="text-2xl font-black text-slate-950">
                Kurikulum Adaptif Sesuai Jenjangmu
              </h2>
              <p className="mt-1 text-sm text-slate-600">
                Pilih jenjang untuk melihat topik belajar yang disiapkan NARA:
              </p>
            </div>
            <div className="flex flex-wrap gap-2">
              {LEVELS.map((lvl) => {
                const active = selectedLevel === lvl.id;
                return (
                  <button
                    key={lvl.id}
                    type="button"
                    onClick={() => setSelectedLevel(lvl.id)}
                    className={`rounded-xl border-2 border-slate-950 px-4 py-2 text-xs font-extrabold transition ${
                      active
                        ? `${lvl.color} text-slate-950 shadow-[3px_3px_0_#0F172A]`
                        : 'bg-slate-50 text-slate-700 hover:bg-slate-100'
                    }`}
                  >
                    {lvl.id}
                  </button>
                );
              })}
            </div>
          </div>

          <div className="mt-6 grid items-center gap-6 rounded-2xl border-2 border-slate-950 bg-[#FFFDF7] p-5 md:grid-cols-12">
            <div className="md:col-span-6">
              <span
                className={`inline-block rounded-lg border-2 border-slate-950 px-3 py-0.5 text-xs font-extrabold ${currentLevel.color}`}
              >
                {currentLevel.label}
              </span>
              <p className="mt-3 text-sm leading-relaxed text-slate-700">{currentLevel.summary}</p>
            </div>
            <div className="grid grid-cols-2 gap-2.5 md:col-span-6">
              {currentLevel.topics.map((topic) => (
                <div
                  key={topic}
                  className="flex items-center gap-2 rounded-xl border-2 border-slate-950 bg-white px-3 py-2.5 text-xs font-bold text-slate-800"
                >
                  <CheckCircle2 className="h-4 w-4 shrink-0 text-[#1E56F0]" />
                  <span>{topic}</span>
                </div>
              ))}
            </div>
          </div>
        </div>
      </section>

      {/* ===================== 5. COMPACT CTA + FOOTER ===================== */}
      <section className="mx-auto max-w-6xl px-4 pb-16 pt-6 sm:px-6">
        <div className="flex flex-col items-start justify-between gap-6 rounded-3xl border-2 border-slate-950 bg-[#1E56F0] p-7 text-white shadow-[7px_7px_0_#0F172A] md:flex-row md:items-center sm:p-9">
          <div>
            <div className="inline-flex items-center gap-1.5 rounded-full border border-white/30 bg-white/15 px-3 py-1 text-xs font-bold">
              <Zap className="h-3.5 w-3.5 text-amber-300" />
              Gratis untuk Siswa SD, SMP, SMA &amp; SMK
            </div>
            <h2 className="mt-3 text-2xl font-black sm:text-3xl">
              Siap Mulai Petualangan Koding &amp; AI Bareng NARA?
            </h2>
            <p className="mt-1.5 max-w-xl text-sm text-blue-100">
              Daftar pakai email atau akun Google dalam hitungan detik — langsung akses 65 materi,
              latihan, AI Tutor, dan pairing konsol 6-digit.
            </p>
          </div>
          <button
            type="button"
            onClick={() => (user ? onGoDashboard() : onGoAuth('register'))}
            className="inline-flex shrink-0 items-center gap-2 rounded-2xl border-2 border-slate-950 bg-amber-300 px-6 py-3.5 text-sm font-black text-slate-950 shadow-[4px_4px_0_#0F172A] transition hover:-translate-y-0.5 hover:bg-amber-200 active:translate-y-0"
          >
            {user ? 'Masuk Dashboard' : 'Buat Akun Sekarang'}
            <ArrowRight className="h-4 w-4" />
          </button>
        </div>

        <footer className="mt-10 flex flex-col items-center justify-between gap-3 border-t-2 border-slate-950/15 pt-6 text-xs font-semibold text-slate-500 sm:flex-row">
          <div className="flex items-center gap-2">
            <img src="/nara-logo-blue.png" alt="NARA" className="h-5 w-auto" />
            <span>• Nalar, Algoritma, Rekayasa, AI</span>
          </div>
          <span>Ekosistem Edukasi Koding &amp; Kecerdasan Artifisial • nara.my.id</span>
        </footer>
      </section>
    </div>
  );
}

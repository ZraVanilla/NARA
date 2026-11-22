import { useRef, useState } from 'react';
import { motion } from 'motion/react';
import {
  ArrowDown,
  ArrowLeft,
  ArrowRight,
  ArrowUpRight,
  BookOpen,
  Check,
  Code2,
  Cpu,
  Gamepad2,
  Mic,
  SlidersHorizontal,
  Sparkles,
  Wifi,
  Youtube,
  Zap,
} from 'lucide-react';
import { ScrambleText } from '../components/zen/ScrambleText';
import { SwarmReveal } from '../components/ui/SwarmReveal';
import {
  SHADER_PALETTES,
  type ShaderPalette,
  ZenShaderCanvas,
} from '../components/zen/ZenShaderCanvas';
import type { User } from '../types/nara';

interface LandingPageProps {
  user: User | null;
  onGoAuth: (mode?: 'login' | 'register') => void;
  onGoDashboard: () => void;
}

const FEATURE_CARDS = [
  {
    title: 'Mode Belajar (40 Materi SD–SMK)',
    desc: 'Kurikulum Nasional Koding & Kecerdasan Artifisial terstruktur, sinkron antara web & layar konsol.',
    icon: BookOpen,
    badge: 'KKA',
  },
  {
    title: 'Latihan Adaptif & Pembahasan',
    desc: 'Kuis pilihan ganda & isian otomatis lengkap dengan pembahasan salah + embed video YouTube.',
    icon: Zap,
    badge: 'QUIZ',
  },
  {
    title: 'Voice & Vision AI Tutor',
    desc: 'Tanya materi pakai suara bahasa Indonesia atau foto soal lewat kamera OV2640 & web.',
    icon: Mic,
    badge: 'AI',
  },
  {
    title: 'Coding Lab & AI Code Doctor',
    desc: 'Tulis & jalankan kode langsung di browser, selesaikan tantangan, dan debug bareng AI.',
    icon: Code2,
    badge: 'CODE',
  },
];

const SHOWCASE_SLIDES = [
  {
    tag: 'HARDWARE • ESP32-S3',
    title: 'Konsol Handheld ILI9488 4.0"',
    desc: 'Layar 480×320 TFT SPI dengan Cozy Tactile UI, 13 tombol MCP23017, dan joystick presisi ADS1115.',
    gradient: 'from-slate-900 via-blue-950 to-slate-900',
    accent: 'text-sky-400',
    icon: Cpu,
    metrics: ['480×320 px', '16MB Flash', '8MB PSRAM'],
  },
  {
    tag: 'KURIKULUM • SD – SMK',
    title: '40 Materi Resmi KKA',
    desc: 'Dari Berpikir Komputasional SD hingga Rekayasa Prompt & Pemrograman AI untuk SMA/SMK.',
    gradient: 'from-blue-600 via-indigo-700 to-slate-900',
    accent: 'text-blue-200',
    icon: BookOpen,
    metrics: ['SD 8 Bab', 'SMP 6 Bab', 'SMA/SMK 26 Bab'],
  },
  {
    tag: 'EVALUASI • INTERAKTIF',
    title: 'Pembahasan + Video YouTube',
    desc: 'Setiap jawaban salah otomatis dicarikan penjelasan singkat dan video pembelajaran YouTube.',
    gradient: 'from-emerald-700 via-teal-800 to-slate-950',
    accent: 'text-emerald-300',
    icon: Youtube,
    metrics: ['Auto Score', 'Pembahasan', 'YouTube Embed'],
  },
  {
    tag: 'SINKRON • MQTT + WS',
    title: 'Pairing 6-Digit Instan',
    desc: 'Hubungkan konsol fisik ke akun siswa cukup dengan mengetik 6 digit kode di Device Hub.',
    gradient: 'from-violet-700 via-indigo-900 to-slate-950',
    accent: 'text-violet-300',
    icon: Wifi,
    metrics: ['6-Digit Pair', 'Remote Mode', 'Remote TTS'],
  },
];

export function LandingPage({ user, onGoAuth, onGoDashboard }: LandingPageProps) {
  const [palette, setPalette] = useState<ShaderPalette>(SHADER_PALETTES[0]);
  const [speed, setSpeed] = useState(1.0);
  const [glow, setGlow] = useState(1.15);
  const [showShaderPanel, setShowShaderPanel] = useState(false);

  const carouselRef = useRef<HTMLDivElement | null>(null);

  function scrollCarousel(dir: -1 | 1) {
    if (!carouselRef.current) return;
    carouselRef.current.scrollBy({ left: dir * 340, behavior: 'smooth' });
  }

  return (
    <div className="min-h-screen bg-white text-neutral-950">
      {/* ================================================================= */}
      {/* TOP FLOATING GLASSY NAVBAR + HERO WITH IMMEDIATE SWARM REVEAL     */}
      {/* ================================================================= */}
      <SwarmReveal immediate cursors={14} variant="color" duration={2.4} staggerMs={260}>
        <div className="pointer-events-none fixed inset-x-0 top-3 z-50 flex justify-center px-4 sm:px-6">
          <motion.header
            data-swarm="carry"
            initial={{ y: -32, opacity: 0, filter: 'blur(10px)' }}
            animate={{ y: 0, opacity: 1, filter: 'blur(0px)' }}
            transition={{ duration: 0.9, ease: [0.22, 1, 0.36, 1] }}
            className="pointer-events-auto flex h-15 w-full max-w-6xl items-center justify-between rounded-2xl border border-white/60 bg-white/65 px-5 shadow-[0_10px_36px_rgba(15,23,42,0.12),inset_0_1px_0_rgba(255,255,255,0.85)] ring-1 ring-slate-900/5 backdrop-blur-xl backdrop-saturate-150 sm:px-7"
          >
            <a href="#top" className="flex items-center">
              <img src="/nara-logo-blue.png" alt="NARA" className="h-7 w-auto" />
            </a>

            <nav className="hidden items-center gap-8 text-[13px] font-bold text-slate-800 md:flex">
              <a href="#kemampuan" className="transition hover:text-[#1E56F0]">
                Kemampuan
              </a>
              <a href="#cara-kerja" className="transition hover:text-[#1E56F0]">
                Cara Kerja
              </a>
              <a href="#kurikulum" className="transition hover:text-[#1E56F0]">
                Kurikulum KKA
              </a>
              <a href="#konsol" className="transition hover:text-[#1E56F0]">
                Konsol Pintar
              </a>
            </nav>

            <div className="flex items-center gap-2.5">
              {user ? (
                <button
                  type="button"
                  onClick={onGoDashboard}
                  className="rounded-full bg-[#1E56F0] px-5 py-2 text-xs font-bold text-white shadow-sm transition hover:bg-blue-700"
                >
                  Dashboard
                </button>
              ) : (
                <>
                  <button
                    type="button"
                    onClick={() => onGoAuth('login')}
                    className="rounded-full border border-slate-200/80 bg-white/75 px-5 py-2 text-xs font-bold text-slate-800 backdrop-blur-md transition hover:border-slate-300 hover:bg-white"
                  >
                    Masuk
                  </button>
                  <button
                    type="button"
                    onClick={() => onGoAuth('register')}
                    className="rounded-full bg-[#1E56F0] px-5 py-2 text-xs font-bold text-white shadow-sm shadow-blue-600/25 transition hover:bg-blue-700"
                  >
                    Mulai Gratis
                  </button>
                </>
              )}
            </div>
          </motion.header>
        </div>

        {/* ================================================================= */}
        {/* 1. FULLSCREEN CUSTOMIZABLE WEBGL SHADER HERO (Zen Template Style) */}
        {/* ================================================================= */}
        <section
          id="top"
          className="relative flex min-h-[100dvh] flex-col justify-between overflow-hidden bg-[#05060a] pt-24 text-white"
        >
          <ZenShaderCanvas palette={palette} speed={speed} glow={glow} />

          {/* Subtle Shader Studio Trigger inside Hero */}
          <div data-swarm className="relative z-20 mx-auto flex w-full max-w-6xl items-center justify-between px-5 pt-5 sm:px-8">
            <span className="rounded-full border border-white/15 bg-white/10 px-3 py-1 font-mono text-[10px] font-bold tracking-wider text-white/80 backdrop-blur-md">
              NARA WEBGL STUDIO
            </span>

            <button
              type="button"
              onClick={() => setShowShaderPanel((s) => !s)}
              className="inline-flex items-center gap-1.5 rounded-full border border-white/15 bg-white/10 px-3.5 py-1.5 text-xs font-bold text-white/90 backdrop-blur-md transition hover:bg-white/20"
            >
              <SlidersHorizontal className="h-3.5 w-3.5" />
              <span>Kustom Shader</span>
            </button>
          </div>

          {/* Center Hero Mark & Copy */}
          <div className="relative z-20 mx-auto flex max-w-4xl flex-col items-center px-5 text-center">
            <div data-swarm="carry" className="mb-6 flex flex-col items-center">
              <img
                src="/nara-logo-white.png"
                alt="NARA"
                className="h-16 w-auto drop-shadow-[0_0_40px_rgba(56,189,248,0.45)] sm:h-24 md:h-28"
              />
              <p className="mt-4 font-mono text-[11px] font-bold tracking-[0.32em] text-white/75 uppercase sm:text-xs">
                NALAR • ALGORITMA • REKAYASA • AI
              </p>
            </div>

            <h1
              data-swarm="text"
              className="max-w-2xl text-2xl font-bold tracking-tight text-white/95 sm:text-4xl"
            >
              Ekosistem Konsol Fisik ESP32-S3 &amp; Platform Web untuk Belajar Koding dan AI
            </h1>

            <p
              data-swarm="text"
              className="mt-4 max-w-xl text-sm leading-relaxed text-white/65 sm:text-base"
            >
              40 materi Kurikulum Nasional SD–SMK, kuis interaktif + video YouTube, Coding Lab, dan
              AI Tutor suara yang tersinkron realtime dengan layar 4.0&quot; ILI9488.
            </p>

            <div
              data-swarm="carry"
              className="mt-8 flex flex-wrap items-center justify-center gap-3"
            >
              <button
                type="button"
                onClick={() => (user ? onGoDashboard() : onGoAuth('register'))}
                style={{ backgroundColor: palette.cardBg, color: palette.cardText }}
                className="inline-flex items-center gap-2 rounded-full px-7 py-3.5 text-sm font-extrabold shadow-xl transition hover:scale-[1.02] active:scale-[0.98]"
              >
                <ScrambleText text={user ? 'BUKA DASHBOARD' : 'MULAI BELAJAR GRATIS'} />
                <ArrowUpRight className="h-4 w-4" />
              </button>

              <a
                href="#kemampuan"
                className="inline-flex items-center gap-2 rounded-full border border-white/20 bg-white/5 px-6 py-3.5 text-sm font-bold text-white backdrop-blur-md transition hover:bg-white/15"
              >
                Jelajahi Kemampuan
                <ArrowDown className="h-4 w-4" />
              </a>
            </div>
          </div>

          {/* Bottom Hero Bar + Customizable Shader Control Panel */}
          <div data-swarm className="relative z-20 mx-auto flex w-full max-w-6xl flex-wrap items-end justify-between gap-4 px-5 pb-6 sm:px-8">
          <div className="flex items-center gap-3 text-[11px] font-semibold text-white/55">
            <span className="inline-flex items-center gap-1.5">
              <span className="h-2 w-2 rounded-full bg-emerald-400" />
              Gerakkan kursor untuk interaksi shader
            </span>
          </div>

          {showShaderPanel ? (
            <div className="w-full max-w-xs rounded-2xl border border-white/15 bg-black/75 p-4 text-xs backdrop-blur-xl sm:w-auto">
              <div className="mb-3 flex items-center justify-between">
                <span className="font-mono font-bold text-white">Shader Studio</span>
                <button
                  type="button"
                  onClick={() => setShowShaderPanel(false)}
                  className="text-[11px] text-white/60 hover:text-white"
                >
                  Tutup
                </button>
              </div>

              <div className="mb-3 flex flex-wrap gap-1.5">
                {SHADER_PALETTES.map((p) => (
                  <button
                    key={p.id}
                    type="button"
                    onClick={() => setPalette(p)}
                    className={`flex items-center gap-1.5 rounded-full border px-2.5 py-1 text-[11px] font-bold transition ${
                      palette.id === p.id
                        ? 'border-white bg-white/15 text-white'
                        : 'border-white/10 text-white/65 hover:border-white/30'
                    }`}
                  >
                    <span
                      className="h-2.5 w-2.5 rounded-full"
                      style={{ backgroundColor: p.accentHex }}
                    />
                    {p.name}
                  </button>
                ))}
              </div>

              <div className="space-y-2">
                <label className="flex items-center justify-between gap-3 text-[11px] text-white/75">
                  <span>Kecepatan</span>
                  <input
                    type="range"
                    min={0.2}
                    max={2.4}
                    step={0.1}
                    value={speed}
                    onChange={(e) => setSpeed(Number(e.target.value))}
                    className="w-28 accent-sky-400"
                  />
                </label>
                <label className="flex items-center justify-between gap-3 text-[11px] text-white/75">
                  <span>Intensitas Glow</span>
                  <input
                    type="range"
                    min={0.6}
                    max={1.8}
                    step={0.05}
                    value={glow}
                    onChange={(e) => setGlow(Number(e.target.value))}
                    className="w-28 accent-sky-400"
                  />
                </label>
              </div>
            </div>
          ) : (
            <div className="flex items-center gap-1.5 rounded-full border border-white/10 bg-black/40 p-1 backdrop-blur-md">
              {SHADER_PALETTES.map((p) => (
                <button
                  key={p.id}
                  type="button"
                  title={`Tema ${p.name}`}
                  onClick={() => setPalette(p)}
                  className={`h-5 w-5 rounded-full border-2 transition ${
                    palette.id === p.id ? 'scale-110 border-white' : 'border-transparent opacity-70 hover:opacity-100'
                  }`}
                  style={{ backgroundColor: p.accentHex }}
                />
              ))}
            </div>
          )}
          </div>
        </section>
      </SwarmReveal>

      {/* ================================================================= */}
      {/* 2. GRAPH-PAPER WHITE EDITORIAL BODY                               */}
      {/* ================================================================= */}
      <div
        className="bg-white"
        style={{
          backgroundImage:
            'linear-gradient(to right, rgba(15,23,42,0.035) 1px, transparent 1px), linear-gradient(to bottom, rgba(15,23,42,0.035) 1px, transparent 1px)',
          backgroundSize: '44px 44px',
        }}
      >
        {/* SECTION: KEMAMPUAN UTAMA (Zen 2x2 Bold Accent Cards + PixelUI SwarmReveal) */}
        <section id="kemampuan" className="mx-auto max-w-6xl px-5 py-20 sm:px-8 sm:py-24">
          <SwarmReveal cursors={14} variant="color" status duration={2.4} staggerMs={260}>
            <div className="mb-10 max-w-xl">
              <h2 data-swarm className="text-3xl font-extrabold tracking-tight text-neutral-950 sm:text-4xl">
                Fitur Utama
              </h2>
              <p data-swarm="text" className="mt-2.5 text-sm leading-relaxed text-neutral-500 sm:text-base">
                Semua yang dibutuhkan siswa SD–SMK untuk menguasai Koding &amp; Kecerdasan Artifisial
                dalam satu ruang belajar terpadu.
              </p>
            </div>

            <div className="grid gap-4 md:grid-cols-2">
              {FEATURE_CARDS.map((card) => {
                const Icon = card.icon;
                return (
                  <button
                    key={card.title}
                    type="button"
                    data-swarm="carry"
                    onClick={() => (user ? onGoDashboard() : onGoAuth('register'))}
                    style={{ backgroundColor: palette.cardBg, color: palette.cardText }}
                    className="group relative flex min-h-[156px] items-center justify-between gap-4 overflow-hidden rounded-2xl p-6 text-left shadow-sm transition-transform duration-200 hover:-translate-y-1 sm:p-7"
                  >
                    <div className="max-w-[70%] space-y-1.5">
                      <h3 className="text-lg font-extrabold leading-snug sm:text-xl">{card.title}</h3>
                      <p className="text-xs leading-relaxed opacity-85 sm:text-sm">{card.desc}</p>
                    </div>

                    <div className="flex shrink-0 items-center gap-3">
                      <div className="flex h-16 w-16 flex-col items-center justify-center rounded-2xl border-2 border-current/25 bg-black/10">
                        <Icon className="h-7 w-7" />
                        <span className="mt-0.5 font-mono text-[9px] font-extrabold tracking-wider">
                          {card.badge}
                        </span>
                      </div>
                      <ArrowUpRight className="h-5 w-5 transition-transform group-hover:translate-x-0.5 group-hover:-translate-y-0.5" />
                    </div>
                  </button>
                );
              })}
            </div>
          </SwarmReveal>
        </section>

        {/* SECTION: KURIKULUM KKA & EKOSISTEM (Zen Horizontal Carousel + SwarmReveal) */}
        <section id="kurikulum" className="mx-auto max-w-6xl px-5 py-12 sm:px-8 sm:py-16">
          <SwarmReveal cursors={12} variant="color" duration={2.3} staggerMs={240}>
            <div data-swarm className="mb-8 flex items-end justify-between gap-4">
              <div>
                <h2 className="text-3xl font-extrabold tracking-tight text-neutral-950 sm:text-4xl">
                  Ekosistem NARA
                </h2>
                <p className="mt-2 text-sm text-neutral-500">
                  Kurasi pengalaman belajar lintas perangkat: konsol fisik, server AI, &amp; web.
                </p>
              </div>
              <div className="hidden items-center gap-2 sm:flex">
                <button
                  type="button"
                  aria-label="Sebelumnya"
                  onClick={() => scrollCarousel(-1)}
                  className="flex h-10 w-10 items-center justify-center rounded-full border border-neutral-300 bg-white text-neutral-800 transition hover:bg-neutral-950 hover:text-white"
                >
                  <ArrowLeft className="h-4 w-4" />
                </button>
                <button
                  type="button"
                  aria-label="Berikutnya"
                  onClick={() => scrollCarousel(1)}
                  className="flex h-10 w-10 items-center justify-center rounded-full border border-neutral-300 bg-white text-neutral-800 transition hover:bg-neutral-950 hover:text-white"
                >
                  <ArrowRight className="h-4 w-4" />
                </button>
              </div>
            </div>

            <div
              ref={carouselRef}
              className="flex snap-x snap-mandatory gap-5 overflow-x-auto pb-4"
              style={{ scrollbarWidth: 'none' }}
            >
              {SHOWCASE_SLIDES.map((s) => {
                const Icon = s.icon;
                return (
                  <div
                    key={s.title}
                    data-swarm="carry"
                    className={`flex min-w-[290px] snap-start flex-col justify-between rounded-3xl bg-gradient-to-br p-6 text-white shadow-lg sm:min-w-[330px] sm:p-7 ${s.gradient}`}
                  >
                    <div>
                      <div className="mb-5 flex items-center justify-between">
                        <span className={`font-mono text-[10px] font-bold tracking-wider ${s.accent}`}>
                          {s.tag}
                        </span>
                        <div className="rounded-xl bg-white/10 p-2.5">
                          <Icon className="h-5 w-5 text-white" />
                        </div>
                      </div>
                      <h3 className="text-xl font-extrabold leading-tight">{s.title}</h3>
                      <p className="mt-2.5 text-xs leading-relaxed text-white/75 sm:text-sm">
                        {s.desc}
                      </p>
                    </div>

                    <div className="mt-8 flex flex-wrap gap-1.5 border-t border-white/15 pt-4">
                      {s.metrics.map((m) => (
                        <span
                          key={m}
                          className="rounded-full bg-white/10 px-2.5 py-1 font-mono text-[10px] font-semibold text-white/90"
                        >
                          {m}
                        </span>
                      ))}
                    </div>
                  </div>
                );
              })}
            </div>
          </SwarmReveal>
        </section>

        {/* SECTION: AI TUTOR & KONSOL PINTAR (SwarmReveal) */}
        <section id="konsol" className="mx-auto max-w-6xl px-5 py-20 sm:px-8 sm:py-24">
          <SwarmReveal cursors={14} variant="color" duration={2.4} staggerMs={240}>
            <div className="grid items-center gap-12 lg:grid-cols-12">
              <div className="space-y-6 lg:col-span-5">
                <div data-swarm className="inline-flex items-center gap-1.5 rounded-full border border-neutral-200 bg-white px-3 py-1 text-xs font-bold text-neutral-700 shadow-xs">
                  <Sparkles className="h-3.5 w-3.5 text-blue-600" />
                  Konsol Fisik + AI Tutor
                </div>

                <h2 data-swarm="text" className="text-3xl font-extrabold tracking-tight text-neutral-950 sm:text-4xl">
                  AI Tutor &amp; Konsol Belajar Terintegrasi
                </h2>

                <p data-swarm="text" className="text-sm leading-relaxed text-neutral-600 sm:text-base">
                  Percakapan lebih pintar, belajar lebih fokus. Hubungkan konsol ESP32-S3 kamu dengan
                  dashboard web lewat kode 6-digit untuk sinkronisasi penuh.
                </p>

                <ul data-swarm className="space-y-3 pt-1 text-sm font-semibold text-neutral-800">
                  {[
                    'Layar 4.0" ILI9488 480×320 dengan Cozy Tactile UI',
                    'Kontrol Gamepad MCP23017 + Joystick ADS1115',
                    'Tanya Suara (id-ID) & Kamera Vision 24/7',
                    'Remote Ganti Mode Konsol Langsung dari Web',
                  ].map((point) => (
                    <li key={point} className="flex items-center gap-2.5">
                      <span
                        style={{ backgroundColor: palette.cardBg, color: palette.cardText }}
                        className="flex h-5 w-5 shrink-0 items-center justify-center rounded-full"
                      >
                        <Check className="h-3 w-3 stroke-[3]" />
                      </span>
                      <span>{point}</span>
                    </li>
                  ))}
                </ul>

                <div data-swarm="carry" className="pt-2">
                  <button
                    type="button"
                    onClick={() => (user ? onGoDashboard() : onGoAuth('register'))}
                    style={{ backgroundColor: palette.cardBg, color: palette.cardText }}
                    className="inline-flex items-center gap-2 rounded-full px-6 py-3 text-xs font-extrabold shadow-md transition hover:opacity-90"
                  >
                    <Gamepad2 className="h-4 w-4" />
                    <ScrambleText text={user ? 'BUKA DEVICE HUB' : 'COBA DASHBOARD SEKARANG'} />
                    <ArrowUpRight className="h-4 w-4" />
                  </button>
                </div>
              </div>

              <div className="lg:col-span-7">
                <div className="grid gap-4 sm:grid-cols-2">
                  <div data-swarm="carry" className="rounded-3xl border border-neutral-200 bg-neutral-950 p-6 text-white shadow-xl sm:col-span-2">
                    <div className="mb-4 flex items-center justify-between">
                      <span className="inline-flex items-center gap-2 font-mono text-[11px] font-bold text-sky-400">
                        <span className="h-2 w-2 rounded-full bg-emerald-400" />
                        NARA AI TUTOR • REALTIME
                      </span>
                      <span className="rounded-full bg-white/10 px-2.5 py-0.5 font-mono text-[10px] text-white/75">
                        id-ID • Voice &amp; Vision
                      </span>
                    </div>

                    <div className="space-y-3 text-xs sm:text-sm">
                      <div className="ml-auto max-w-[85%] rounded-2xl rounded-tr-sm bg-[#1E56F0] px-4 py-2.5 text-white">
                        NARA, apa bedanya perulangan <code className="font-mono">for</code> dan{' '}
                        <code className="font-mono">while</code> di Python?
                      </div>
                      <div className="max-w-[90%] rounded-2xl rounded-tl-sm border border-white/10 bg-white/5 px-4 py-3 text-slate-200">
                        <p className="leading-relaxed">
                          Singkatnya: pakai <strong className="text-white">for</strong> kalau kamu
                          sudah tahu berapa kali mau mengulang, dan pakai{' '}
                          <strong className="text-white">while</strong> kalau ingin mengulang selama
                          kondisi tertentu masih benar!
                        </p>
                        <div className="mt-3 flex h-7 items-center gap-1">
                          {[0.1, 0.3, 0.2, 0.5, 0.15, 0.4, 0.25, 0.6, 0.2, 0.35, 0.5, 0.18].map(
                            (d, idx) => (
                              <span
                                key={idx}
                                className="nara-wave-bar h-5 w-1 rounded-full bg-sky-400/80"
                                style={{ animationDelay: `${d}s` }}
                              />
                            ),
                          )}
                          <span className="ml-2 font-mono text-[10px] text-slate-400">
                            Suara AI siap diputar di Web &amp; Konsol
                          </span>
                        </div>
                      </div>
                    </div>
                  </div>

                  <div data-swarm="carry" className="rounded-2xl border border-neutral-200 bg-white p-5 shadow-xs">
                    <p className="font-mono text-[11px] font-bold text-blue-600">HARDWARE SPEC</p>
                    <p className="mt-1 text-base font-extrabold text-neutral-900">
                      ESP32-S3 + ILI9488 4.0&quot;
                    </p>
                    <p className="mt-1 text-xs leading-relaxed text-neutral-500">
                      Dual-core 240MHz, 16MB Flash, 8MB PSRAM, layar 480×320 SPI TFT &amp; audio I2S.
                    </p>
                  </div>

                  <div data-swarm="carry" className="rounded-2xl border border-neutral-200 bg-white p-5 shadow-xs">
                    <p className="font-mono text-[11px] font-bold text-emerald-600">SINKRONISASI</p>
                    <p className="mt-1 text-base font-extrabold text-neutral-900">
                      Pairing 6-Digit MQTT
                    </p>
                    <p className="mt-1 text-xs leading-relaxed text-neutral-500">
                      Hubungkan konsol ke akun siswa sekali klik, lalu kontrol mode langsung dari web.
                    </p>
                  </div>
                </div>
              </div>
            </div>
          </SwarmReveal>
        </section>

        {/* SECTION: CARA KERJA & AYO MULAI (SwarmReveal) */}
        <section
          id="cara-kerja"
          className="border-t border-neutral-200/80 bg-white/80 py-20 backdrop-blur-xs sm:py-24"
        >
          <SwarmReveal cursors={10} variant="color" duration={2.3} staggerMs={240}>
            <div className="mx-auto grid max-w-6xl items-start gap-10 px-5 sm:px-8 lg:grid-cols-12">
              <div className="lg:col-span-5">
                <h2 data-swarm className="text-4xl font-extrabold tracking-tight text-neutral-950 sm:text-5xl">
                  Ayo mulai.
                </h2>
                <p data-swarm="text" className="mt-3 max-w-sm text-sm leading-relaxed text-neutral-500">
                  Buat akun siswa gratis untuk mengakses 40 materi KKA, kuis adaptif, Coding Lab, dan
                  pairing konsol NARA.
                </p>
              </div>

              <div data-swarm="carry" className="rounded-3xl border border-neutral-200 bg-white p-6 shadow-sm sm:p-8 lg:col-span-7">
                <div className="grid gap-4 sm:grid-cols-2">
                  <div className="rounded-2xl bg-neutral-50 p-4">
                    <p className="font-mono text-xs font-bold text-neutral-400">01 / AKUN SISWA</p>
                    <p className="mt-1 text-sm font-extrabold text-neutral-900">
                      Daftar atau Login Google
                    </p>
                    <p className="mt-1 text-xs text-neutral-500">
                      Pilih jenjang SD, SMP, SMA, atau SMK untuk kurikulum adaptif.
                    </p>
                  </div>
                  <div className="rounded-2xl bg-neutral-50 p-4">
                    <p className="font-mono text-xs font-bold text-neutral-400">02 / KONSOL FISIK</p>
                    <p className="mt-1 text-sm font-extrabold text-neutral-900">
                      Pairing Kode 6-Digit
                    </p>
                    <p className="mt-1 text-xs text-neutral-500">
                      Masukkan 6 digit dari layar ILI9488 langsung di Device Hub.
                    </p>
                  </div>
                </div>

                <div className="mt-6 flex flex-wrap items-center gap-3">
                  <button
                    type="button"
                    onClick={() => (user ? onGoDashboard() : onGoAuth('register'))}
                    style={{ backgroundColor: palette.cardBg, color: palette.cardText }}
                    className="inline-flex items-center gap-2 rounded-full px-6 py-3 text-xs font-extrabold shadow-sm transition hover:opacity-90"
                  >
                    <ScrambleText text={user ? 'MASUK KE DASHBOARD' : 'DAFTAR AKUN SISWA'} />
                    <ArrowUpRight className="h-4 w-4" />
                  </button>
                  {!user && (
                    <button
                      type="button"
                      onClick={() => onGoAuth('login')}
                      className="rounded-full border border-neutral-300 px-5 py-3 text-xs font-bold text-neutral-700 transition hover:border-neutral-900 hover:text-neutral-950"
                    >
                      Sudah punya akun? Masuk
                    </button>
                  )}
                </div>
              </div>
            </div>
          </SwarmReveal>
        </section>

        {/* BLUE HORIZON GRADIENT FOOTER (Sesuai Referensi + SwarmReveal) */}
        <SwarmReveal cursors={8} variant="color" duration={2.2} staggerMs={240}>
          <footer
            className="relative overflow-hidden pt-28 pb-12 text-white"
            style={{
              background:
                'linear-gradient(180deg, #ffffff 0%, #dbeafe 22%, #3b82f6 52%, #1e4ed8 78%, #102a7a 100%)',
            }}
          >
            <div className="mx-auto flex max-w-6xl flex-col items-start justify-between gap-6 px-5 sm:flex-row sm:items-center sm:px-8">
              <div data-swarm="carry" className="flex flex-wrap items-center gap-3.5">
                <img src="/nara-logo-white.png" alt="NARA" className="h-6 w-auto" />
                <span className="hidden h-4 w-px bg-white/35 sm:inline-block" />
                <p className="font-mono text-xs text-white/90">
                  © {new Date().getFullYear()} NARA · Platform Edukasi Koding &amp; AI Indonesia
                </p>
              </div>

              <nav data-swarm className="flex flex-wrap items-center gap-6 text-xs font-bold text-white">
                <a href="#kemampuan" className="transition hover:text-blue-200">
                  Kemampuan
                </a>
                <a href="#cara-kerja" className="transition hover:text-blue-200">
                  Cara Kerja
                </a>
                <a href="#kurikulum" className="transition hover:text-blue-200">
                  Kurikulum KKA
                </a>
                <a href="#konsol" className="transition hover:text-blue-200">
                  Konsol Pintar
                </a>
              </nav>
            </div>
          </footer>
        </SwarmReveal>
      </div>
    </div>
  );
}

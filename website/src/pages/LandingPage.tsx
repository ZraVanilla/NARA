import { lazy, Suspense, useEffect, useRef, useState } from 'react';
import { ArrowDown, ArrowRight, ArrowUpRight, BookOpen, Check, Code2, MessageCircle, Minus, Play, Plus, Volume2 } from 'lucide-react';
import { motion, useReducedMotion } from 'motion/react';
import type { User } from '../types/nara';
import { useLandingHandoff } from '../components/landing/useLandingHandoff';
import './landing.css';

const MascotScene = lazy(() => import('../components/landing/MascotScene'));

interface LandingPageProps {
  user: User | null;
  onGoAuth: (mode?: 'login' | 'register') => void;
  onGoDashboard: () => void;
}

const CURRICULUM = [
  { id: 'SD', label: 'Sekolah Dasar', grades: '1–6', mascotAlt: 'Maskot NARA memakai kemeja putih, celana merah, dan topi sekolah merah putih', topics: ['Berpikir komputasional', 'Keamanan informasi', 'Mengenal kecerdasan artifisial'] },
  { id: 'SMP', label: 'Sekolah Menengah Pertama', grades: '7–9', mascotAlt: 'Maskot NARA memakai kemeja putih dan celana biru dongker', topics: ['Koding dan algoritma', 'Data dan konten digital', 'Etika dan risiko AI'] },
  { id: 'SMA', label: 'Sekolah Menengah Atas', grades: '10–12', mascotAlt: 'Maskot NARA memakai kemeja putih dan celana abu-abu', topics: ['Pemrograman Python', 'Analisis data', 'Dasar machine learning'] },
  { id: 'SMK', label: 'Sekolah Menengah Kejuruan', grades: '10–12', mascotAlt: 'Maskot NARA memakai baju praktik dan memegang laptop', topics: ['Literasi AI di dunia kerja', 'Otomasi dan integrasi API', 'Proyek dan portofolio'] },
];

const FEATURES = [
  { id: 'lesson', name: 'Belajar', icon: BookOpen },
  { id: 'quiz', name: 'Latihan', icon: Check },
  { id: 'tutor', name: 'Tutor AI', icon: MessageCircle },
  { id: 'lab', name: 'Coding Lab', icon: Code2 },
] as const;

type FeatureId = typeof FEATURES[number]['id'];

const MAX_REPETITIONS = 8;
type LoopResult = { count: number; run: number };

function describeLoop(count: number) {
  if (count === 0) return 'range(0) kosong, jadi print(i) tidak dijalankan.';
  const values = count === 1 ? 'angka 0' : `angka 0 sampai ${count - 1}`;
  return `range(${count}) menghasilkan ${values}. print(i) berjalan ${count} kali.`;
}

interface LoopDemoProps {
  count: number;
  result: LoopResult | null;
  onChange: (delta: number) => void;
  onRun: () => void;
}

function LoopDemo({ count, result, onChange, onRun }: LoopDemoProps) {
  const [canSpeak, setCanSpeak] = useState(false);
  const reducedMotion = useReducedMotion();
  const explanation = result && describeLoop(result.count);

  useEffect(() => {
    if (!('speechSynthesis' in window)) return;
    setCanSpeak(true);
    return () => window.speechSynthesis.cancel();
  }, []);

  function speak() {
    if (!explanation || !canSpeak) return;
    window.speechSynthesis.cancel();
    const utterance = new SpeechSynthesisUtterance(explanation);
    utterance.lang = 'id-ID';
    window.speechSynthesis.speak(utterance);
  }

  return (
    <div className="landing-workbench" data-ui>
      <div className="landing-workbench-cell">
        <p className="landing-workbench-label">Python</p>
        <pre className="landing-code"><code><span>for</span>{' i '}<span>in</span>{' range('}<b>{count}</b>{'):\n    print(i)'}</code></pre>
        <div className="landing-controls">
          <div className="landing-stepper" role="group" aria-label="Jumlah pengulangan">
            <button type="button" aria-label="Kurangi pengulangan" onClick={() => onChange(-1)} disabled={count === 0}><Minus size={16} /></button>
            <span aria-live="polite">{count}</span>
            <button type="button" aria-label="Tambah pengulangan" onClick={() => onChange(1)} disabled={count === MAX_REPETITIONS}><Plus size={16} /></button>
          </div>
          <motion.button type="button" className="landing-button" whileTap={reducedMotion ? undefined : { scale: 0.96 }} onClick={onRun}><Play size={16} fill="currentColor" /> Jalankan</motion.button>
        </div>
      </div>
      <div className="landing-workbench-cell landing-output">
        <div className="landing-output-head">
          <p className="landing-workbench-label">Hasil</p>
          {canSpeak && result && <button type="button" className="landing-sound" onClick={speak} aria-label="Bacakan penjelasan"><Volume2 size={19} /></button>}
        </div>
        <div className="landing-pixel-result" aria-hidden="true">
          {Array.from({ length: MAX_REPETITIONS }, (_, i) => (
            i < (result?.count ?? 0) ? (
              <motion.span key={`${result?.run}-${i}`} className="landing-result-pixel" initial={reducedMotion ? false : { scale: 0.45, opacity: 0 }} animate={{ scale: 1, opacity: 1 }} transition={reducedMotion ? { duration: 0 } : { delay: i * 0.055, duration: 0.21 }}>
                {i}
              </motion.span>
            ) : <span className="landing-result-pixel landing-result-pixel-empty" key={`empty-${i}`} />
          ))}
        </div>
        <p className="landing-explanation">{explanation ?? 'Jalankan kode untuk melihat hasilnya.'}</p>
      </div>
    </div>
  );
}

function LearningPreview() {
  const [feature, setFeature] = useState<FeatureId>('quiz');
  const [answer, setAnswer] = useState<string | null>(null);

  return (
    <div className="landing-learning" data-feature={feature} data-enter>
      <div className="landing-learning-modes" role="group" aria-label="Cara belajar di NARA">
        {FEATURES.map(({ id, name, icon: Icon }) => (
          <button key={id} type="button" aria-pressed={feature === id} aria-controls="landing-learning-preview" onClick={() => setFeature(id)}>
            <Icon size={18} aria-hidden="true" /> {name}
          </button>
        ))}
      </div>
      <div className="landing-learning-preview" id="landing-learning-preview" data-ui>
        <div className="landing-learning-content" key={feature}>
          {feature === 'quiz' && <>
            <h3>Angka terakhir dari <code>range(3)</code>?</h3>
            <p>Pilih satu jawaban.</p>
            <div className="landing-preview-answers" role="group" aria-label="Jawaban latihan">
              {['1', '2', '3'].map((choice) => (
                <button key={choice} type="button" aria-pressed={answer === choice} data-feedback={answer === choice ? choice === '2' ? 'correct' : 'incorrect' : undefined} onClick={() => setAnswer(choice)}>{choice}</button>
              ))}
            </div>
            <p className="landing-preview-feedback" role="status">{answer === '2' ? 'Benar. range(3) menghasilkan 0, 1, dan 2.' : answer ? 'Coba lagi. Hitung tiga angka mulai dari 0.' : ''}</p>
          </>}
          {feature === 'lesson' && <>
            <h3>Perulangan, satu langkah demi satu.</h3>
            <p><code>range(3)</code> memberi program tiga angka: 0, 1, dan 2. Perintah di dalam <code>for</code> berjalan sekali untuk setiap angka.</p>
            <div className="landing-preview-steps" aria-label="Urutan angka">{[0, 1, 2].map((item) => <span key={item}>{item}</span>)}</div>
          </>}
          {feature === 'tutor' && <>
            <h3>Contoh percakapan dengan Tutor AI</h3>
            <div className="landing-preview-chat">
              <p>Kenapa hasilnya berhenti di 2?</p>
              <p>Karena <code>range(3)</code> mulai dari 0 dan berhenti tepat sebelum 3.</p>
            </div>
          </>}
          {feature === 'lab' && <>
            <h3>Uji kode dan lihat hasilnya.</h3>
            <pre className="landing-code"><code>for i in range(3):{'\n    '}print(i)</code></pre>
            <a href="#panggung" className="landing-preview-link">Coba di demo Python <ArrowUpRight size={17} aria-hidden="true" /></a>
          </>}
        </div>
      </div>
    </div>
  );
}

export function LandingPage({ user, onGoAuth, onGoDashboard }: LandingPageProps) {
  const [activeLevel, setActiveLevel] = useState('SMP');
  const [renderMascot, setRenderMascot] = useState(false);
  const [count, setCount] = useState(5);
  const [result, setResult] = useState<LoopResult | null>(null);
  const [heroRun, setHeroRun] = useState(0);
  const landingRef = useRef<HTMLDivElement>(null);
  const { pose, paintMascot } = useLandingHandoff(landingRef);
  const level = CURRICULUM.find((item) => item.id === activeLevel) ?? CURRICULUM[1];
  const startLabel = user ? 'Buka dashboard' : 'Mulai belajar';

  useEffect(() => {
    const media = window.matchMedia('(min-width: 681px) and (prefers-reduced-motion: no-preference)');
    const sync = () => setRenderMascot(media.matches);
    sync();
    media.addEventListener('change', sync);
    return () => media.removeEventListener('change', sync);
  }, []);

  useEffect(() => {
    if (!landingRef.current || !('IntersectionObserver' in window)) return;
    const observer = new IntersectionObserver((entries) => {
      entries.forEach(({ target, isIntersecting }) => {
        if (!isIntersecting) return;
        target.classList.add('landing-entered');
        observer.unobserve(target);
      });
    }, { threshold: 0.14 });
    landingRef.current.querySelectorAll('[data-enter]').forEach((element) => observer.observe(element));
    return () => observer.disconnect();
  }, []);

  function startLearning() {
    if (user) onGoDashboard();
    else onGoAuth('register');
  }

  function runLoop() {
    if ('speechSynthesis' in window) window.speechSynthesis.cancel();
    setResult((previous) => ({ count, run: (previous?.run ?? 0) + 1 }));
  }

  return (
    <div className="landing" id="atas" ref={landingRef}>
      <a className="landing-skip" href="#konten">Lewati ke konten</a>
      <header className="landing-header">
        <div className="landing-container landing-header-inner">
          <a className="landing-logo" href="#atas" aria-label="NARA, bagian atas halaman"><img src="/nara-logo-white.png" alt="NARA" width="90" height="29" /></a>
          <nav className="landing-nav" aria-label="Navigasi utama">
            <a href="#panggung">Demo</a>
            <a href="#kurikulum">Kurikulum</a>
            <a href="#fitur">Fitur</a>
          </nav>
          <div className="landing-header-actions">
            {!user && <button type="button" className="landing-text-button" onClick={() => onGoAuth('login')}>Masuk</button>}
            <button type="button" className="landing-button landing-button-quiet" onClick={startLearning}>{user ? 'Dashboard' : 'Daftar'} <ArrowUpRight size={15} /></button>
          </div>
        </div>
      </header>

      <main id="konten" tabIndex={-1}>
        <section className="landing-hero" aria-labelledby="landing-title">
          <div className="landing-hero-copy">
            <h1 id="landing-title" data-enter>Kode pertamamu.<br />Jalankan di sini.</h1>
            <p data-enter>Belajar koding dan AI sesuai kelasmu. Mulai dengan satu contoh Python dan lihat apa yang dikerjakan setiap baris.</p>
            <div className="landing-hero-actions" data-enter>
              <button type="button" className="landing-button" aria-controls="landing-hero-output" onClick={() => { runLoop(); setHeroRun((run) => run + 1); }}><Play size={16} fill="currentColor" aria-hidden="true" /> Jalankan Python</button>
              <a className="landing-text-button" href="#panggung">Ubah angkanya <ArrowDown size={16} aria-hidden="true" /></a>
            </div>
          </div>
          <div className="landing-mascot-stage">
            <div className="landing-fan">
              <div className="landing-fan-card landing-fan-lab" aria-hidden="true">
                <div className="landing-fan-copy"><strong>Coding Lab</strong><span>Eksperimen kode</span></div>
                <div className="landing-fan-object landing-fan-terminal"><span /><b>&gt;_</b><i /></div>
              </div>
              <div className="landing-fan-card landing-fan-lessons" aria-hidden="true">
                <div className="landing-fan-copy"><strong>Belajar</strong><span>Materi sesuai kelas</span></div>
                <div className="landing-fan-object landing-fan-book"><i /><i /></div>
              </div>
              <div className="landing-fan-card landing-fan-tutor" aria-hidden="true">
                <div className="landing-fan-copy"><strong>Tutor AI</strong><span>Tanya NARA</span></div>
                <div className="landing-fan-object landing-fan-bubbles"><i /><i /></div>
              </div>
              <div className="landing-fan-card landing-fan-quiz" aria-hidden="true">
                <div className="landing-fan-copy"><strong>Latihan</strong><span>Kuis dan pembahasan</span></div>
                <div className="landing-fan-object landing-fan-tiles"><i /><i /><i /><i /></div>
              </div>
              <div className="landing-fan-card landing-fan-center">
                <div className="landing-fan-copy" aria-hidden="true"><strong>NARA</strong></div>
                <div className="landing-stage-art" role="img" aria-label="Maskot rubah biru NARA">
                  <div className="landing-stage-shadow" />
                  <img className="landing-mascot-poster" src="/nara-mascot-v2.webp" alt="" width="650" height="650" fetchPriority="high" />
                  {renderMascot && <Suspense fallback={null}><MascotScene run={heroRun} pose={pose} paintMascot={paintMascot} /></Suspense>}
                </div>
              </div>
            </div>
            <div className="landing-stage-sample" data-ui>
              <div>
                <p>Python</p>
                <pre><code><span>for</span>{' i '}<span>in</span>{' range('}<b>{count}</b>{'):\n    print(i)'}</code></pre>
              </div>
              <div id="landing-hero-output" className="landing-stage-output">
                <p>Hasil</p>
                <div className="landing-stage-pixels" aria-hidden="true">
                  {Array.from({ length: MAX_REPETITIONS }, (_, value) => (
                    value < (result?.count ?? 0)
                      ? <span className="landing-stage-pixel-active" key={`${result?.run}-${value}`} style={{ animationDelay: `${value * 65}ms` }}>{value}</span>
                      : <span key={`empty-${value}`} />
                  ))}
                </div>
                <p className="landing-stage-status">{result ? `${result.count} hasil${result.count > 0 ? ` · ${result.count === 1 ? '0' : `0–${result.count - 1}`}` : ''}` : 'Siap dijalankan'}</p>
              </div>
            </div>
          </div>
          <div role="status" className="sr-only">{result && <span key={result.run}>{describeLoop(result.count)}</span>}</div>
        </section>

        <section id="panggung" className="landing-demo-section" aria-labelledby="landing-demo">
          <div className="landing-container landing-section">
            <div className="landing-section-heading">
              <h2 id="landing-demo" data-enter>Coba perulangan.</h2>
              <p data-enter>Ubah jumlah pengulangan, lalu jalankan kode untuk melihat angka yang dicetak oleh Python.</p>
            </div>
            <LoopDemo count={count} result={result} onChange={(delta) => setCount((value) => Math.max(0, Math.min(MAX_REPETITIONS, value + delta)))} onRun={runLoop} />
          </div>
        </section>

        <div className="landing-pixel-flight" aria-hidden="true">
          {Array.from({ length: MAX_REPETITIONS }, (_, index) => (
            <span key={index} className="landing-flight-pixel" hidden={index >= (result?.count ?? 3)}>{result ? index : ''}</span>
          ))}
        </div>

        <section id="kurikulum" className="landing-container landing-section landing-curriculum" aria-labelledby="landing-levels">
          <div className="landing-section-heading">
            <h2 id="landing-levels" data-enter>Belajar sesuai kelasmu.</h2>
            <p data-enter>Pilih jenjang untuk melihat contoh materi koding dan kecerdasan artifisial.</p>
          </div>
          <div className="landing-curriculum-body" data-level={activeLevel} data-enter>
            <div className="landing-levels" role="group" aria-label="Jenjang pendidikan">
              {CURRICULUM.map((item) => (
                <button key={item.id} type="button" aria-pressed={item.id === activeLevel} aria-controls="landing-curriculum-preview" onClick={() => setActiveLevel(item.id)}>
                  {item.id}<span>Kelas {item.grades}</span>
                </button>
              ))}
            </div>
            <div className="landing-level-content" id="landing-curriculum-preview" aria-live="polite">
              <div>
                <h3>{level.label}</h3>
                <ul>{level.topics.map((topic) => <li key={topic}>{topic}</li>)}</ul>
              </div>
              <img
                key={level.id}
                className="landing-level-skin"
                src={`/nara-mascot-${level.id.toLowerCase()}.webp`}
                width="650"
                height="650"
                loading="lazy"
                alt={level.mascotAlt}
              />
            </div>
          </div>
        </section>

        <section id="fitur" className="landing-features-section" aria-labelledby="landing-feature-heading">
          <div className="landing-container landing-section landing-features">
            <div className="landing-section-heading">
              <h2 id="landing-feature-heading" data-enter>Satu konsep, empat cara.</h2>
              <p data-enter>Coba pahami perulangan lewat materi, kuis, tutor, atau kode.</p>
            </div>
            <LearningPreview />
          </div>
        </section>
        <section className="landing-container landing-section landing-end" aria-labelledby="landing-start">
          <div className="landing-end-card" data-enter>
            <div className="landing-end-copy">
              <h2 id="landing-start">Lanjut belajar bareng NARA.</h2>
              <p>Pilih kelasmu dan lanjutkan materi yang belum selesai.</p>
              <button type="button" className="landing-button" onClick={startLearning}>{startLabel} <ArrowRight size={18} aria-hidden="true" /></button>
            </div>
            <div className="landing-end-art" aria-hidden="true">
              <img src="/nara-mascot-v2.webp" alt="" width="650" height="650" loading="lazy" />
            </div>
          </div>
        </section>
      </main>

      <footer className="landing-footer">
        <div className="landing-container">
          <a className="landing-logo" href="#atas" aria-label="NARA, kembali ke atas"><img src="/nara-logo-white.png" alt="NARA" width="76" height="24" /></a>
          <span>© {new Date().getFullYear()} NARA</span>
        </div>
      </footer>
    </div>
  );
}

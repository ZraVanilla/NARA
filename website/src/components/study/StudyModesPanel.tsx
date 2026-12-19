import { useEffect, useState } from 'react';
import {
  Check,
  Flame,
  Layers,
  Puzzle,
  RotateCcw,
  Sparkles,
  ThumbsDown,
  ThumbsUp,
  X,
} from 'lucide-react';
import { naraApi } from '../../api/client';
import type { MaterialStudyKit } from '../../types/nara';

export type StudyModeTab = 'read' | 'flashcard' | 'truefalse' | 'cloze';

interface StudyModesPanelProps {
  mode: Exclude<StudyModeTab, 'read'>;
  kit: MaterialStudyKit | null;
  loading: boolean;
}

export function StudyModesPanel({ mode, kit, loading }: StudyModesPanelProps) {
  if (loading) {
    return (
      <div className="flex flex-col items-center justify-center py-14 text-slate-400">
        <Sparkles className="mb-2 h-6 w-6 animate-pulse text-blue-500" />
        <p className="text-xs font-semibold">Menyiapkan kartu belajar interaktif...</p>
      </div>
    );
  }

  if (!kit) {
    return (
      <div className="rounded-2xl border border-dashed border-white/[0.09] p-8 text-center text-xs text-slate-400">
        Mode belajar interaktif belum tersedia untuk materi ini.
      </div>
    );
  }

  if (mode === 'flashcard') return <FlashcardMode kit={kit} />;
  if (mode === 'truefalse') return <TrueFalseCardMode kit={kit} />;
  return <ClozeRecallMode kit={kit} />;
}

/* ==================== 1. FLASHCARD (KARTU BALIK) ==================== */
function FlashcardMode({ kit }: { kit: MaterialStudyKit }) {
  const cards = kit.flashcards;
  const [queue, setQueue] = useState<number[]>(() => cards.map((_, i) => i));
  const [known, setKnown] = useState<number>(0);
  const [flipped, setFlipped] = useState(false);

  useEffect(() => {
    setQueue(cards.map((_, i) => i));
    setKnown(0);
    setFlipped(false);
  }, [kit.material_id, cards]);

  if (cards.length === 0) {
    return (
      <p className="py-10 text-center text-xs text-slate-400">
        Belum ada flashcard untuk materi ini.
      </p>
    );
  }

  const finished = queue.length === 0;
  const current = !finished ? cards[queue[0]] : null;
  const pct = Math.round((known / cards.length) * 100);

  function handleMark(understood: boolean) {
    if (queue.length === 0) return;
    const [head, ...rest] = queue;
    setFlipped(false);
    if (understood) {
      setKnown((k) => k + 1);
      setQueue(rest);
      if (rest.length === 0) {
        naraApi
          .triggerCompanionReact({
            event_type: 'flashcard_done',
            topic: kit.title,
            force: true,
          })
          .catch(() => {});
      }
    } else {
      setQueue([...rest, head]);
    }
  }

  function handleReset() {
    setQueue(cards.map((_, i) => i));
    setKnown(0);
    setFlipped(false);
  }

  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between text-xs">
        <span className="inline-flex items-center gap-1.5 font-bold text-slate-200">
          <Layers className="h-4 w-4 text-blue-400" />
          Flashcard Pemahaman ({known}/{cards.length} paham)
        </span>
        <span className="font-bold text-blue-400">{pct}%</span>
      </div>
      <div className="h-2 overflow-hidden rounded-full bg-white/[0.06]">
        <div
          className="h-full rounded-full bg-blue-600 transition-all duration-300"
          style={{ width: `${pct}%` }}
        />
      </div>

      {finished ? (
        <div className="rounded-3xl border border-emerald-400/25 bg-emerald-500/15 p-8 text-center">
          <p className="text-lg font-extrabold text-emerald-300">
            Keren! Semua {cards.length} kartu sudah kamu pahami 🎉
          </p>
          <p className="mt-1 text-xs text-emerald-300">
            Coba lanjut ke Kartu Benar/Salah atau Lengkapi Kalimat untuk menguji ingatanmu.
          </p>
          <button
            type="button"
            onClick={handleReset}
            className="mt-4 inline-flex items-center gap-1.5 rounded-xl bg-emerald-600 px-4 py-2 text-xs font-bold text-white hover:bg-emerald-700"
          >
            <RotateCcw className="h-3.5 w-3.5" />
            Ulangi Flashcard
          </button>
        </div>
      ) : current ? (
        <>
          <button
            type="button"
            onClick={() => setFlipped((f) => !f)}
            className={`flex min-h-[220px] w-full flex-col justify-between rounded-3xl border-2 p-6 text-left shadow-sm transition-all ${
              flipped
                ? 'border-blue-500 bg-blue-500/15'
                : 'border-white/[0.09] bg-[#112866] hover:border-blue-400/40'
            }`}
          >
            <div className="flex items-center justify-between">
              <span className="rounded-full bg-slate-900 px-3 py-1 text-[10px] font-bold uppercase tracking-wide text-white">
                {flipped ? 'Jawaban / Penjelasan' : current.tag}
              </span>
              <span className="text-[11px] font-semibold text-slate-400">
                Sisa {queue.length} kartu
              </span>
            </div>

            <div className="my-5 whitespace-pre-wrap text-base font-bold leading-relaxed text-white">
              {flipped ? current.back : current.front}
            </div>

            <p className="text-center text-[11px] font-semibold text-blue-400">
              {flipped ? 'Klik kartu untuk kembali ke pertanyaan' : 'Klik kartu untuk membalik & melihat jawaban'}
            </p>
          </button>

          <div className="grid grid-cols-2 gap-3">
            <button
              type="button"
              onClick={() => handleMark(false)}
              className="inline-flex items-center justify-center gap-2 rounded-2xl border border-amber-400/35 bg-amber-500/10 px-4 py-3 text-xs font-extrabold text-amber-300 transition hover:bg-amber-500/20"
            >
              <RotateCcw className="h-4 w-4" />
              Ulangi Nanti
            </button>
            <button
              type="button"
              onClick={() => handleMark(true)}
              className="inline-flex items-center justify-center gap-2 rounded-2xl bg-emerald-600 px-4 py-3 text-xs font-extrabold text-white transition hover:bg-emerald-700"
            >
              <Check className="h-4 w-4" />
              Sudah Paham
            </button>
          </div>
        </>
      ) : null}
    </div>
  );
}

/* ==================== 2. KARTU BENAR / SALAH KILAT ==================== */
function TrueFalseCardMode({ kit }: { kit: MaterialStudyKit }) {
  const cards = kit.true_false_cards;
  const [idx, setIdx] = useState(0);
  const [score, setScore] = useState(0);
  const [streak, setStreak] = useState(0);
  const [picked, setPicked] = useState<boolean | null>(null);

  useEffect(() => {
    setIdx(0);
    setScore(0);
    setStreak(0);
    setPicked(null);
  }, [kit.material_id, cards]);

  const finished = idx >= cards.length;
  const current = !finished ? cards[idx] : null;

  function choose(val: boolean) {
    if (!current || picked !== null) return;
    setPicked(val);
    const ok = val === current.is_true;
    const nextStreak = ok ? streak + 1 : 0;
    if (ok) {
      setScore((s) => s + 1);
      setStreak(nextStreak);
    } else {
      setStreak(0);
    }
    naraApi
      .triggerCompanionReact({
        event_type: ok ? 'study_correct' : 'study_wrong',
        detail: ok ? undefined : current.explanation,
        combo: nextStreak,
      })
      .catch(() => {});
  }

  function nextCard() {
    setPicked(null);
    setIdx((i) => i + 1);
  }

  function reset() {
    setIdx(0);
    setScore(0);
    setStreak(0);
    setPicked(null);
  }

  useEffect(() => {
    function onKey(e: KeyboardEvent) {
      if (finished) return;
      if (picked === null) {
        if (e.key === 'ArrowLeft') choose(false);
        if (e.key === 'ArrowRight') choose(true);
      } else if (e.key === 'Enter' || e.key === ' ') {
        e.preventDefault();
        nextCard();
      }
    }
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  });

  if (cards.length === 0) {
    return (
      <p className="py-10 text-center text-xs text-slate-400">
        Belum ada kartu Benar/Salah untuk materi ini.
      </p>
    );
  }

  if (finished) {
    const pct = Math.round((score / cards.length) * 100);
    return (
      <div className="rounded-3xl border border-blue-400/25 bg-blue-500/15 p-8 text-center">
        <p className="text-3xl font-black text-blue-300">{pct}%</p>
        <p className="mt-1 text-base font-extrabold text-white">
          Kartu Benar/Salah Selesai! ({score}/{cards.length} benar)
        </p>
        <button
          type="button"
          onClick={reset}
          className="mt-4 inline-flex items-center gap-1.5 rounded-xl bg-blue-600 px-4 py-2 text-xs font-bold text-white hover:bg-blue-700"
        >
          <RotateCcw className="h-3.5 w-3.5" />
          Main Lagi
        </button>
      </div>
    );
  }

  const isCorrect = picked !== null && current !== null && picked === current.is_true;

  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between text-xs">
        <span className="font-bold text-slate-200">
          Kartu {idx + 1} dari {cards.length} • Skor: {score}
        </span>
        <span className="inline-flex items-center gap-1 rounded-full bg-amber-500/10 px-2.5 py-1 font-extrabold text-amber-300">
          <Flame className="h-3.5 w-3.5" />
          Combo {streak}
        </span>
      </div>

      <div
        className={`rounded-3xl border-2 p-6 shadow-sm transition-all ${
          picked === null
            ? 'border-white/[0.09] bg-[#112866]'
            : isCorrect
              ? 'border-emerald-400 bg-emerald-500/15'
              : 'border-rose-400 bg-rose-500/15'
        }`}
      >
        <p className="text-[11px] font-bold uppercase tracking-wider text-slate-400">
          Benar atau Salah?
        </p>
        <p className="mt-3 text-base font-extrabold leading-relaxed text-white">
          {current?.statement}
        </p>

        {picked !== null && current && (
          <div className="mt-4 rounded-2xl bg-[#112866]/90 p-3.5 text-xs leading-relaxed text-slate-200">
            <span
              className={`mr-1.5 inline-block rounded-md px-2 py-0.5 font-extrabold ${
                isCorrect ? 'bg-emerald-500/15 text-emerald-300' : 'bg-rose-500/15 text-rose-300'
              }`}
            >
              {isCorrect ? 'TEPAT!' : 'KURANG TEPAT'}
            </span>
            {current.explanation}
          </div>
        )}
      </div>

      {picked === null ? (
        <div className="grid grid-cols-2 gap-3">
          <button
            type="button"
            onClick={() => choose(false)}
            className="inline-flex items-center justify-center gap-2 rounded-2xl border-2 border-rose-400/35 bg-rose-500/10 px-4 py-3.5 text-sm font-extrabold text-rose-300 transition hover:bg-rose-500/20"
          >
            <ThumbsDown className="h-4 w-4" />
            SALAH (←)
          </button>
          <button
            type="button"
            onClick={() => choose(true)}
            className="inline-flex items-center justify-center gap-2 rounded-2xl border-2 border-emerald-400/35 bg-emerald-500/10 px-4 py-3.5 text-sm font-extrabold text-emerald-300 transition hover:bg-emerald-500/20"
          >
            <ThumbsUp className="h-4 w-4" />
            BENAR (→)
          </button>
        </div>
      ) : (
        <button
          type="button"
          onClick={nextCard}
          className="w-full rounded-2xl bg-slate-900 px-4 py-3 text-xs font-extrabold text-white transition hover:bg-slate-800"
        >
          {idx + 1 >= cards.length ? 'Lihat Hasil →' : 'Kartu Berikutnya →'}
        </button>
      )}
    </div>
  );
}

/* ==================== 3. LENGKAPI KALIMAT (CLOZE RECALL) ==================== */
function ClozeRecallMode({ kit }: { kit: MaterialStudyKit }) {
  const cards = kit.cloze_cards;
  const [idx, setIdx] = useState(0);
  const [score, setScore] = useState(0);
  const [picked, setPicked] = useState<string | null>(null);

  useEffect(() => {
    setIdx(0);
    setScore(0);
    setPicked(null);
  }, [kit.material_id, cards]);

  if (cards.length === 0) {
    return (
      <p className="py-10 text-center text-xs text-slate-400">
        Belum cukup kalimat untuk mode Lengkapi Kalimat pada materi ini.
      </p>
    );
  }

  const finished = idx >= cards.length;
  const current = !finished ? cards[idx] : null;

  function choose(opt: string) {
    if (!current || picked !== null) return;
    setPicked(opt);
    const ok = opt.toLowerCase() === current.answer.toLowerCase();
    if (ok) {
      setScore((s) => s + 1);
    }
    naraApi
      .triggerCompanionReact({
        event_type: ok ? 'study_correct' : 'study_wrong',
        detail: ok ? undefined : `Kata yang tepat adalah ${current.answer}. ${current.explanation}`,
      })
      .catch(() => {});
  }

  function reset() {
    setIdx(0);
    setScore(0);
    setPicked(null);
  }

  if (finished) {
    return (
      <div className="rounded-3xl border border-indigo-400/25 bg-indigo-500/15 p-8 text-center">
        <p className="text-2xl font-black text-indigo-300">
          {score}/{cards.length} Kalimat Lengkap!
        </p>
        <p className="mt-1 text-xs text-slate-300">
          Latihan active recall membantu kamu mengingat istilah penting jauh lebih lama.
        </p>
        <button
          type="button"
          onClick={reset}
          className="mt-4 inline-flex items-center gap-1.5 rounded-xl bg-indigo-600 px-4 py-2 text-xs font-bold text-white hover:bg-indigo-700"
        >
          <RotateCcw className="h-3.5 w-3.5" />
          Ulangi Latihan
        </button>
      </div>
    );
  }

  const isCorrect =
    picked !== null && current !== null && picked.toLowerCase() === current.answer.toLowerCase();

  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between text-xs">
        <span className="inline-flex items-center gap-1.5 font-bold text-slate-200">
          <Puzzle className="h-4 w-4 text-indigo-400" />
          Lengkapi Kalimat ({idx + 1}/{cards.length})
        </span>
        <span className="font-bold text-indigo-400">Skor: {score}</span>
      </div>

      <div className="rounded-3xl border-2 border-white/[0.09] bg-[#112866] p-6">
        <p className="text-sm font-semibold leading-loose text-slate-100">
          {current?.sentence_before}
          <span
            className={`mx-1 inline-block rounded-lg border-2 px-3 py-0.5 font-extrabold ${
              picked === null
                ? 'border-dashed border-indigo-400 bg-indigo-500/10 text-indigo-400'
                : isCorrect
                  ? 'border-emerald-400 bg-emerald-500/10 text-emerald-300'
                  : 'border-rose-400 bg-rose-500/10 text-rose-300'
            }`}
          >
            {picked ?? '_______'}
          </span>
          {current?.sentence_after}
        </p>

        {picked !== null && current && !isCorrect && (
          <p className="mt-3 text-xs font-bold text-emerald-300">
            Kata yang tepat: <span className="underline">{current.answer}</span>
          </p>
        )}
      </div>

      <div className="grid grid-cols-2 gap-2.5">
        {current?.options.map((opt) => {
          const selectedThis = picked === opt;
          const isAnswer = opt.toLowerCase() === current.answer.toLowerCase();
          let style = 'border-white/[0.09] bg-[#112866] text-slate-100 hover:border-indigo-400 hover:bg-indigo-500/15';
          if (picked !== null) {
            if (isAnswer) style = 'border-emerald-400 bg-emerald-500/10 text-emerald-300';
            else if (selectedThis) style = 'border-rose-400 bg-rose-500/10 text-rose-300';
            else style = 'border-white/[0.06] bg-[#08163D] text-slate-400';
          }
          return (
            <button
              key={opt}
              type="button"
              disabled={picked !== null}
              onClick={() => choose(opt)}
              className={`flex items-center justify-between rounded-2xl border-2 px-4 py-3 text-xs font-extrabold transition ${style}`}
            >
              <span>{opt}</span>
              {picked !== null && isAnswer && <Check className="h-4 w-4 text-emerald-600" />}
              {picked !== null && selectedThis && !isAnswer && <X className="h-4 w-4 text-rose-600" />}
            </button>
          );
        })}
      </div>

      {picked !== null && (
        <button
          type="button"
          onClick={() => {
            setPicked(null);
            setIdx((i) => i + 1);
          }}
          className="w-full rounded-2xl bg-indigo-600 px-4 py-3 text-xs font-extrabold text-white hover:bg-indigo-700"
        >
          {idx + 1 >= cards.length ? 'Lihat Hasil →' : 'Kalimat Berikutnya →'}
        </button>
      )}
    </div>
  );
}

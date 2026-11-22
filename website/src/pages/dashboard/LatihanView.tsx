import { useEffect, useState } from 'react';
import {
  CheckCircle2,
  ChevronLeft,
  ChevronRight,
  Loader2,
  Play,
  RotateCcw,
  Trophy,
  XCircle,
  Youtube,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import type {
  PracticeSessionListItem,
  PracticeSessionResult,
  QuestionItem,
  User,
  YouTubeVideo,
} from '../../types/nara';

interface LatihanViewProps {
  user: User;
}

const LEVELS = ['SD', 'SMP', 'SMA', 'SMK'];

function extractYouTubeEmbed(video: YouTubeVideo): string | null {
  if (video.embed_url) return video.embed_url;
  const id = video.video_id || video.id;
  if (id) return `https://www.youtube.com/embed/${id}`;
  if (video.url) {
    const m = video.url.match(/(?:v=|youtu\.be\/)([\w-]{11})/);
    if (m) return `https://www.youtube.com/embed/${m[1]}`;
  }
  return null;
}

export function LatihanView({ user }: LatihanViewProps) {
  const [level, setLevel] = useState(user.education_level || 'SD');
  const [count, setCount] = useState(10);
  const [starting, setStarting] = useState(false);
  const [submitting, setSubmitting] = useState(false);
  const [error, setError] = useState('');

  // Active quiz state
  const [sessionId, setSessionId] = useState<number | null>(null);
  const [questions, setQuestions] = useState<QuestionItem[]>([]);
  const [currentIdx, setCurrentIdx] = useState(0);
  const [answers, setAnswers] = useState<Record<number, string>>({});

  // Result + YouTube recommendations per wrong question
  const [result, setResult] = useState<PracticeSessionResult | null>(null);
  const [videosByQ, setVideosByQ] = useState<Record<number, YouTubeVideo | null>>({});

  // History
  const [history, setHistory] = useState<PracticeSessionListItem[]>([]);

  useEffect(() => {
    naraApi
      .listPracticeSessions()
      .then((res) => setHistory(res.items || []))
      .catch(() => {});
  }, [result]);

  async function handleStart() {
    setStarting(true);
    setError('');
    setResult(null);
    setVideosByQ({});
    try {
      const res = await naraApi.startPracticeSession({
        education_level: level,
        question_count: count,
      });
      if (!res.questions || res.questions.length === 0) {
        setError(`Belum ada soal tersedia untuk jenjang ${level}. Coba pilih jenjang lain.`);
        return;
      }
      setSessionId(res.session_id);
      setQuestions(res.questions);
      setCurrentIdx(0);
      setAnswers({});
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal memulai sesi latihan.');
    } finally {
      setStarting(false);
    }
  }

  async function handleSubmit() {
    if (sessionId == null) return;
    setSubmitting(true);
    setError('');
    try {
      const payload = questions.map((q) => ({
        question_id: q.id,
        answer: answers[q.id] ?? '',
      }));
      const res = await naraApi.submitPracticeSession(sessionId, payload);
      setResult(res);

      // Fetch YouTube video recommendations for wrong answers
      const wrongItems = (res.answers || []).filter((a) => !a.is_correct);
      wrongItems.slice(0, 6).forEach((ans) => {
        const qObj = questions.find((q) => q.id === ans.question_id);
        const query = qObj ? qObj.question_text.slice(0, 80) : ans.correct_answer;
        naraApi
          .searchYouTube(query, level)
          .then((list) => {
            if (list.length > 0) {
              setVideosByQ((prev) => ({ ...prev, [ans.question_id]: list[0] }));
            }
          })
          .catch(() => {});
      });
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal mengirim jawaban latihan.');
    } finally {
      setSubmitting(false);
    }
  }

  function resetQuiz() {
    setSessionId(null);
    setQuestions([]);
    setAnswers({});
    setResult(null);
    setVideosByQ({});
    setCurrentIdx(0);
  }

  // --- Result View ---
  if (result) {
    const wrongAnswers = (result.answers || []).filter((a) => !a.is_correct);
    return (
      <div className="space-y-6">
        <div className="rounded-3xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
          <div className="flex flex-col items-center text-center">
            <div className="mb-3 flex h-14 w-14 items-center justify-center rounded-2xl bg-amber-50 text-amber-500">
              <Trophy className="h-7 w-7" />
            </div>
            <h2 className="text-2xl font-extrabold text-slate-900">Latihan Selesai!</h2>
            <p className="mt-1 text-sm text-slate-500">
              Kamu menjawab benar <strong>{result.correct_count}</strong> dari{' '}
              <strong>{result.total_questions}</strong> soal.
            </p>
            <div className="mt-4 text-5xl font-black text-blue-600">
              {Math.round(result.percentage)}%
            </div>
            <button
              type="button"
              onClick={resetQuiz}
              className="mt-6 inline-flex items-center gap-2 rounded-xl bg-blue-600 px-5 py-2.5 text-sm font-bold text-white transition hover:bg-blue-700"
            >
              <RotateCcw className="h-4 w-4" />
              Mulai Latihan Lagi
            </button>
          </div>
        </div>

        {/* Pembahasan Jawaban Salah */}
        <div className="space-y-4">
          <h3 className="text-lg font-extrabold text-slate-900">
            {wrongAnswers.length === 0
              ? 'Sempurna! Semua jawaban kamu benar 🎉'
              : `Pembahasan Jawaban yang Salah (${wrongAnswers.length})`}
          </h3>

          {wrongAnswers.map((ans) => {
            const qObj = questions.find((q) => q.id === ans.question_id);
            const vid = videosByQ[ans.question_id];
            const embedUrl = vid ? extractYouTubeEmbed(vid) : null;
            return (
              <div
                key={ans.question_id}
                className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
              >
                <p className="text-sm font-bold text-slate-900">
                  {qObj?.question_text || `Soal #${ans.question_id}`}
                </p>

                <div className="mt-3 flex flex-wrap gap-3 text-xs font-bold">
                  <span className="inline-flex items-center gap-1.5 rounded-lg bg-rose-50 px-3 py-1.5 text-rose-700 line-through">
                    <XCircle className="h-3.5 w-3.5 no-underline" />
                    Jawabanmu: {ans.user_answer || '(kosong)'}
                  </span>
                  <span className="inline-flex items-center gap-1.5 rounded-lg bg-emerald-50 px-3 py-1.5 text-emerald-700">
                    <CheckCircle2 className="h-3.5 w-3.5" />
                    Jawaban Benar: {ans.correct_answer}
                  </span>
                </div>

                {ans.explanation && (
                  <p className="mt-3 rounded-xl bg-slate-50 p-3.5 text-xs leading-relaxed text-slate-700">
                    <strong className="text-slate-900">Penjelasan:</strong> {ans.explanation}
                  </p>
                )}

                {embedUrl && vid && (
                  <div className="mt-4">
                    <p className="mb-2 flex items-center gap-1.5 text-xs font-bold text-rose-600">
                      <Youtube className="h-4 w-4" />
                      Video Pembelajaran Terkait: {vid.title}
                    </p>
                    <div className="aspect-video w-full max-w-md overflow-hidden rounded-xl border border-slate-200 bg-slate-900">
                      <iframe
                        src={embedUrl}
                        title={vid.title}
                        className="h-full w-full"
                        allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture"
                        allowFullScreen
                      />
                    </div>
                  </div>
                )}
              </div>
            );
          })}
        </div>
      </div>
    );
  }

  // --- Active Quiz View ---
  if (sessionId != null && questions.length > 0) {
    const q = questions[currentIdx];
    const selectedVal = answers[q.id] || '';
    const answeredCount = Object.values(answers).filter((v) => v.trim() !== '').length;

    return (
      <div className="mx-auto max-w-3xl space-y-5">
        <div className="flex items-center justify-between">
          <span className="rounded-full bg-blue-50 px-3 py-1 text-xs font-bold text-blue-700">
            Soal {currentIdx + 1} / {questions.length}
          </span>
          <span className="text-xs font-semibold text-slate-500">
            Terjawab: {answeredCount}/{questions.length}
          </span>
        </div>

        {/* Progress Bar */}
        <div className="h-2 w-full overflow-hidden rounded-full bg-slate-200">
          <div
            className="h-full rounded-full bg-blue-600 transition-all"
            style={{ width: `${((currentIdx + 1) / questions.length) * 100}%` }}
          />
        </div>

        <div className="rounded-3xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
          <div className="mb-3 flex items-center gap-2 text-[11px] font-bold uppercase text-slate-400">
            <span>{q.question_type.replace('_', ' ')}</span>
            <span>•</span>
            <span>{q.difficulty}</span>
            <span>•</span>
            <span>{q.points} poin</span>
          </div>

          <h2 className="text-lg font-extrabold leading-relaxed text-slate-900">
            {q.question_text}
          </h2>

          {/* Answer Input Area */}
          <div className="mt-6 space-y-2.5">
            {q.options && Object.keys(q.options).length > 0 ? (
              Object.entries(q.options).map(([key, text]) => {
                const isSelected = selectedVal === key;
                return (
                  <button
                    key={key}
                    type="button"
                    onClick={() => setAnswers((prev) => ({ ...prev, [q.id]: key }))}
                    className={`flex w-full items-center gap-3 rounded-2xl border-2 px-4 py-3.5 text-left text-sm font-semibold transition ${
                      isSelected
                        ? 'border-blue-600 bg-blue-50 text-blue-900'
                        : 'border-slate-200 bg-white text-slate-700 hover:border-blue-300'
                    }`}
                  >
                    <span
                      className={`flex h-7 w-7 shrink-0 items-center justify-center rounded-lg text-xs font-extrabold ${
                        isSelected ? 'bg-blue-600 text-white' : 'bg-slate-100 text-slate-600'
                      }`}
                    >
                      {key}
                    </span>
                    <span>{text}</span>
                  </button>
                );
              })
            ) : q.question_type === 'true_false' ? (
              <div className="grid grid-cols-2 gap-3">
                {['Benar', 'Salah'].map((opt) => (
                  <button
                    key={opt}
                    type="button"
                    onClick={() => setAnswers((prev) => ({ ...prev, [q.id]: opt }))}
                    className={`rounded-2xl border-2 py-4 text-sm font-extrabold transition ${
                      selectedVal === opt
                        ? 'border-blue-600 bg-blue-50 text-blue-700'
                        : 'border-slate-200 bg-white text-slate-700 hover:border-blue-300'
                    }`}
                  >
                    {opt}
                  </button>
                ))}
              </div>
            ) : (
              <input
                type="text"
                value={selectedVal}
                onChange={(e) => setAnswers((prev) => ({ ...prev, [q.id]: e.target.value }))}
                placeholder="Ketik jawaban singkatmu di sini..."
                className="w-full rounded-2xl border-2 border-slate-200 px-4 py-3.5 text-sm outline-none focus:border-blue-600"
              />
            )}
          </div>

          <div className="mt-7 flex items-center justify-between border-t border-slate-100 pt-5">
            <button
              type="button"
              disabled={currentIdx === 0}
              onClick={() => setCurrentIdx((i) => Math.max(0, i - 1))}
              className="inline-flex items-center gap-1.5 rounded-xl border border-slate-200 px-4 py-2.5 text-xs font-bold text-slate-600 transition hover:bg-slate-50 disabled:opacity-40"
            >
              <ChevronLeft className="h-4 w-4" />
              Sebelumnya
            </button>

            {currentIdx < questions.length - 1 ? (
              <button
                type="button"
                onClick={() => setCurrentIdx((i) => Math.min(questions.length - 1, i + 1))}
                className="inline-flex items-center gap-1.5 rounded-xl bg-blue-600 px-5 py-2.5 text-xs font-bold text-white transition hover:bg-blue-700"
              >
                Selanjutnya
                <ChevronRight className="h-4 w-4" />
              </button>
            ) : (
              <button
                type="button"
                disabled={submitting}
                onClick={handleSubmit}
                className="inline-flex items-center gap-2 rounded-xl bg-emerald-600 px-5 py-2.5 text-xs font-bold text-white transition hover:bg-emerald-700 disabled:opacity-60"
              >
                {submitting && <Loader2 className="h-3.5 w-3.5 animate-spin" />}
                Selesai &amp; Lihat Nilai
              </button>
            )}
          </div>
        </div>
      </div>
    );
  }

  // --- Setup View ---
  return (
    <div className="space-y-6">
      <div>
        <h1 className="text-2xl font-extrabold text-slate-900">Mode Latihan — Kuis Adaptif</h1>
        <p className="text-sm text-slate-500">
          Uji pemahaman Koding &amp; AI lengkap dengan pembahasan dan rekomendasi video YouTube.
        </p>
      </div>

      {error && (
        <div className="rounded-2xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-700">
          {error}
        </div>
      )}

      <div className="rounded-3xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
        <div className="grid gap-6 md:grid-cols-2">
          <div>
            <label className="mb-2 block text-xs font-bold text-slate-700">Pilih Jenjang Soal</label>
            <div className="grid grid-cols-4 gap-2">
              {LEVELS.map((lv) => (
                <button
                  key={lv}
                  type="button"
                  onClick={() => setLevel(lv)}
                  className={`rounded-xl py-2.5 text-xs font-extrabold transition ${
                    level === lv
                      ? 'bg-blue-600 text-white shadow-sm'
                      : 'border border-slate-200 bg-slate-50 text-slate-700 hover:bg-slate-100'
                  }`}
                >
                  {lv}
                </button>
              ))}
            </div>
          </div>

          <div>
            <label className="mb-2 block text-xs font-bold text-slate-700">Jumlah Soal</label>
            <div className="grid grid-cols-3 gap-2">
              {[5, 10, 15].map((n) => (
                <button
                  key={n}
                  type="button"
                  onClick={() => setCount(n)}
                  className={`rounded-xl py-2.5 text-xs font-extrabold transition ${
                    count === n
                      ? 'bg-blue-600 text-white shadow-sm'
                      : 'border border-slate-200 bg-slate-50 text-slate-700 hover:bg-slate-100'
                  }`}
                >
                  {n} Soal
                </button>
              ))}
            </div>
          </div>
        </div>

        <button
          type="button"
          disabled={starting}
          onClick={handleStart}
          className="mt-6 inline-flex items-center gap-2 rounded-xl bg-blue-600 px-6 py-3 text-sm font-bold text-white shadow-md shadow-blue-600/20 transition hover:bg-blue-700 disabled:opacity-60"
        >
          {starting ? <Loader2 className="h-4 w-4 animate-spin" /> : <Play className="h-4 w-4" />}
          Mulai Sesi Latihan
        </button>
      </div>

      {/* History */}
      {history.length > 0 && (
        <div className="rounded-3xl border border-slate-200 bg-white p-6 shadow-sm">
          <h2 className="mb-4 text-base font-extrabold text-slate-900">Riwayat Latihan Terakhir</h2>
          <div className="divide-y divide-slate-100">
            {history.slice(0, 6).map((item) => (
              <div key={item.id} className="flex items-center justify-between py-3 text-xs">
                <div>
                  <p className="font-bold text-slate-800">
                    Jenjang {item.education_level || 'Umum'} • {item.total_questions} soal
                  </p>
                  <p className="text-slate-400">
                    {new Date(item.created_at).toLocaleString('id-ID')}
                  </p>
                </div>
                <span
                  className={`rounded-full px-3 py-1 font-extrabold ${
                    item.percentage >= 75
                      ? 'bg-emerald-50 text-emerald-700'
                      : 'bg-amber-50 text-amber-700'
                  }`}
                >
                  {Math.round(item.percentage)}% ({item.correct_count}/{item.total_questions})
                </span>
              </div>
            ))}
          </div>
        </div>
      )}
    </div>
  );
}

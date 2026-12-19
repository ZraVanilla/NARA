import { useEffect, useState } from 'react';
import {
  CheckCircle2,
  ChevronLeft,
  ChevronRight,
  ClipboardCheck,
  Loader2,
  Play,
  RotateCcw,
  XCircle,
  Youtube,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import { ActivityHeader } from './ActivityHeader';
import type {
  PracticeSessionListItem,
  PracticeSessionResult,
  QuestionItem,
  User,
  YouTubeVideo,
} from '../../types/nara';

interface LatihanViewProps {
  user: User;
  onAskTutor: (prompt: string) => void;
  onOpenMaterial: (materialId: number) => void;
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

export function LatihanView({ user, onAskTutor, onOpenMaterial }: LatihanViewProps) {
  const [level, setLevel] = useState(user.education_level?.split('-')[0] || 'SD');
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

  if (result) {
    const wrongAnswers = (result.answers || []).filter((answer) => !answer.is_correct);
    return (
      <div className="dash-activity-page">
        <div className="dash-quiz-result">
          <div>
            <h1>Latihan selesai!</h1>
            <p>{result.correct_count} dari {result.total_questions} soal kamu jawab dengan benar.</p>
            <button type="button" className="dash-primary" onClick={resetQuiz}><RotateCcw size={17} aria-hidden="true" /> Mulai latihan lagi</button>
          </div>
          <div className="dash-quiz-score"><img src="/nara-mascot-v2.webp" alt="" width="650" height="650" /><strong>{Math.round(result.percentage)}%</strong></div>
        </div>

        <section aria-labelledby="quiz-review-title">
          <h2 className="dash-section-title" id="quiz-review-title">
            {wrongAnswers.length ? `Pembahasan Jawaban yang Salah (${wrongAnswers.length})` : 'Semua jawabanmu benar'}
          </h2>
          <div className="dash-quiz-reviews">
            {wrongAnswers.map((answer) => {
              const question = questions.find((item) => item.id === answer.question_id);
              const video = videosByQ[answer.question_id];
              const embed = video && extractYouTubeEmbed(video);
              return (
                <article key={answer.question_id} className="dash-paper dash-review">
                  <h3>{question?.question_text || `Soal #${answer.question_id}`}</h3>
                  <div className="dash-review-answers">
                    <span data-answer="incorrect"><XCircle size={16} aria-hidden="true" /> Jawabanmu: {answer.user_answer || '(kosong)'}</span>
                    <span data-answer="correct"><CheckCircle2 size={16} aria-hidden="true" /> Jawaban benar: {answer.correct_answer}</span>
                  </div>
                  {answer.explanation && <p>{answer.explanation}</p>}
                  {question && <div className="dash-action-row">
                    {question.material_id > 0 && <button type="button" className="dash-secondary" onClick={() => onOpenMaterial(question.material_id)}>Buka materi</button>}
                    <button type="button" className="dash-secondary" onClick={() => onAskTutor(`Bantu aku memahami soal ini: ${question.question_text}\nJawabanku: ${answer.user_answer || '(kosong)'}\nJawaban benar: ${answer.correct_answer}`)}>Tanya Tutor AI</button>
                  </div>}
                  {embed && video && <div className="dash-review-video">
                    <p><Youtube size={17} aria-hidden="true" /> {video.title}</p>
                    <iframe src={embed} title={video.title} loading="lazy" allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture" allowFullScreen />
                  </div>}
                </article>
              );
            })}
          </div>
        </section>
      </div>
    );
  }

  if (sessionId != null && questions.length > 0) {
    const question = questions[currentIdx];
    const selectedAnswer = answers[question.id] || '';
    const answeredCount = Object.values(answers).filter((answer) => answer.trim() !== '').length;
    const options = question.options && Object.keys(question.options).length ? Object.entries(question.options) : null;

    function choose(answer: string) {
      setAnswers((previous) => ({ ...previous, [question.id]: answer }));
    }

    return (
      <div className="dash-activity-page dash-quiz-active">
        <section className="dash-paper dash-quiz-question" aria-labelledby="quiz-question-title">
          <div className="dash-quiz-progress">
            <span>Soal {currentIdx + 1} dari {questions.length}</span><span>{answeredCount} terjawab</span>
            <progress value={answeredCount} max={questions.length} aria-label="Jumlah soal terjawab" />
          </div>
          <div className="dash-quiz-question-body">
            <p>{question.points} poin · {question.difficulty}</p>
            <h1 id="quiz-question-title">{question.question_text}</h1>
            {options ? (
              <div className="dash-quiz-options" role="group" aria-label="Pilihan jawaban">
                {options.map(([key, text]) => <button key={key} type="button" className="dash-choice" aria-pressed={selectedAnswer === key} onClick={() => choose(key)}><span>{key}</span>{text}</button>)}
              </div>
            ) : question.question_type === 'true_false' ? (
              <div className="dash-quiz-options dash-binary" role="group" aria-label="Pilihan jawaban">
                {['Benar', 'Salah'].map((choice) => <button key={choice} type="button" className="dash-choice" aria-pressed={selectedAnswer === choice} onClick={() => choose(choice)}>{choice}</button>)}
              </div>
            ) : <input className="dash-answer-input" type="text" value={selectedAnswer} onChange={(event) => choose(event.target.value)} placeholder="Ketik jawabanmu" aria-label="Jawaban singkat" />}
            {error && <p className="dash-notice-error" role="alert">{error}</p>}
            <footer className="dash-quiz-controls">
              <button type="button" className="dash-secondary" disabled={currentIdx === 0} onClick={() => setCurrentIdx((index) => index - 1)}><ChevronLeft size={17} aria-hidden="true" /> Sebelumnya</button>
              {currentIdx < questions.length - 1 ? (
                <button type="button" className="dash-primary" onClick={() => setCurrentIdx((index) => index + 1)}>Selanjutnya <ChevronRight size={17} aria-hidden="true" /></button>
              ) : (
                <button type="button" className="dash-primary" disabled={submitting} onClick={handleSubmit}>
                  {submitting && <Loader2 size={16} className="motion-safe:animate-spin" aria-hidden="true" />} Selesai &amp; Lihat Nilai
                </button>
              )}
            </footer>
          </div>
        </section>
      </div>
    );
  }

  return (
    <div className="dash-activity-page">
      <ActivityHeader title="Latihan" description="Uji pemahamanmu lalu baca pembahasan setelah menjawab." tone="lilac" icon={ClipboardCheck} />
      {error && <p className="dash-notice-error" role="alert">{error}</p>}
      <div className="dash-quiz-grid">
        <section className="dash-paper dash-quiz-setup" aria-labelledby="quiz-setup-title">
          <h2 id="quiz-setup-title">Siapkan kuis</h2>
          <fieldset><legend>Jenjang soal</legend><div className="dash-choice-row">
            {LEVELS.map((item) => <button key={item} type="button" className="dash-choice" data-level={item} aria-pressed={level === item} onClick={() => setLevel(item)}>{item}</button>)}
          </div></fieldset>
          <fieldset><legend>Jumlah soal</legend><div className="dash-choice-row">
            {[5, 10, 15].map((item) => <button key={item} type="button" className="dash-choice" aria-pressed={count === item} onClick={() => setCount(item)}>{item} soal</button>)}
          </div></fieldset>
          <button type="button" className="dash-primary" disabled={starting} onClick={handleStart}>
            {starting ? <Loader2 size={17} className="motion-safe:animate-spin" aria-hidden="true" /> : <Play size={17} aria-hidden="true" />} Mulai Sesi Latihan
          </button>
        </section>
        <section className="dash-paper dash-quiz-history" aria-labelledby="quiz-history-title">
          <h2 id="quiz-history-title">Riwayat latihan</h2>
          {history.length ? <ul>{history.slice(0, 6).map((item) => <li key={item.id}>
            <div><strong>{item.education_level || 'Umum'} · {item.total_questions} soal</strong><p>{new Date(item.created_at).toLocaleString('id-ID')}</p></div>
            <span data-passed={item.percentage >= 75}>{Math.round(item.percentage)}%</span>
          </li>)}</ul> : <p>Nilai dari kuis yang sudah kamu selesaikan akan muncul di sini.</p>}
        </section>
      </div>
    </div>
  );
}

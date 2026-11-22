import { useEffect, useState } from 'react';
import {
  CheckCircle2,
  Code2,
  Cpu,
  Loader2,
  Play,
  Sparkles,
  Terminal,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import type { Device, ExerciseItem, SubmissionOut, User } from '../../types/nara';

interface CodingLabViewProps {
  user: User;
  devices: Device[];
  onAskDoctor: (prompt: string) => void;
}

const JS_SANDBOX_DEFAULT = `// Sandbox JavaScript NARA — jalankan langsung di browser!
function sapaSiswa(nama, level) {
  return \`Halo \${nama}! Selamat belajar koding di jenjang \${level}.\`;
}

for (let i = 1; i <= 3; i++) {
  console.log(\`Langkah \${i}:\`, sapaSiswa("NARA", "KKA"));
}
`;

export function CodingLabView({ user, devices, onAskDoctor }: CodingLabViewProps) {
  const [exercises, setExercises] = useState<ExerciseItem[]>([]);
  const [selectedEx, setSelectedEx] = useState<ExerciseItem | null>(null);
  const [code, setCode] = useState(JS_SANDBOX_DEFAULT);
  const [output, setOutput] = useState('');
  const [submission, setSubmission] = useState<SubmissionOut | null>(null);
  const [running, setRunning] = useState(false);
  const [syncMsg, setSyncMsg] = useState('');

  useEffect(() => {
    naraApi
      .listExercises({ education_level: user.education_level || undefined })
      .then((res) => {
        setExercises(res.items || []);
      })
      .catch(() => {});
  }, [user.education_level]);

  function selectExercise(ex: ExerciseItem | null) {
    setSelectedEx(ex);
    setSubmission(null);
    setOutput('');
    if (ex) {
      setCode(ex.starter_code || '# Tulis kode solusi kamu di sini\n');
    } else {
      setCode(JS_SANDBOX_DEFAULT);
    }
  }

  async function handleRun() {
    setRunning(true);
    setOutput('');
    setSubmission(null);

    try {
      if (selectedEx) {
        const res = await naraApi.submitExerciseCode(selectedEx.id, code);
        setSubmission(res);
        setOutput(res.output || res.error_message || 'Selesai tanpa output.');
      } else {
        // Local safe-ish JS sandbox capture console.log
        const logs: string[] = [];
        const mockConsole = {
          log: (...args: unknown[]) => logs.push(args.map(String).join(' ')),
          error: (...args: unknown[]) => logs.push('ERROR: ' + args.map(String).join(' ')),
        };
        try {
          const fn = new Function('console', code);
          fn(mockConsole);
          setOutput(logs.length > 0 ? logs.join('\n') : '(Kode selesai dijalankan tanpa console.log)');
        } catch (jsErr) {
          setOutput(`Error: ${jsErr instanceof Error ? jsErr.message : String(jsErr)}`);
        }
      }
    } catch (err) {
      setOutput(err instanceof ApiError ? err.detail : 'Gagal mengeksekusi kode di server.');
    } finally {
      setRunning(false);
    }
  }

  async function handleSyncConsole() {
    const dev = devices[0];
    if (!dev) {
      setSyncMsg('Belum ada konsol terhubung. Pair dulu di Device Hub.');
      return;
    }
    try {
      await naraApi.sendDeviceCommand(dev.device_id, 'set_mode', { mode: 'coding_lab' });
      setSyncMsg(`Mode Coding Lab aktif di konsol ${dev.device_id}!`);
    } catch {
      setSyncMsg('Gagal mengirim mode ke konsol.');
    }
  }

  return (
    <div className="space-y-6">
      <div className="flex flex-col justify-between gap-3 sm:flex-row sm:items-center">
        <div>
          <h1 className="text-2xl font-extrabold text-slate-900">Coding Lab &amp; AI Code Doctor</h1>
          <p className="text-sm text-slate-500">
            Tulis, jalankan, dan uji kode langsung di browser atau selesaikan tantangan server.
          </p>
        </div>
        <button
          type="button"
          onClick={handleSyncConsole}
          className="inline-flex w-fit items-center gap-2 rounded-xl border border-slate-200 bg-white px-4 py-2 text-xs font-bold text-slate-700 shadow-sm hover:bg-slate-50"
        >
          <Cpu className="h-3.5 w-3.5 text-blue-600" />
          Sync Mode ke Konsol
        </button>
      </div>

      {syncMsg && (
        <div className="rounded-xl border border-blue-200 bg-blue-50 px-4 py-2.5 text-xs font-semibold text-blue-800">
          {syncMsg}
        </div>
      )}

      <div className="grid gap-6 lg:grid-cols-12">
        {/* Left: Exercise Picker */}
        <div className="space-y-2.5 lg:col-span-4">
          <button
            type="button"
            onClick={() => selectExercise(null)}
            className={`w-full rounded-2xl border p-4 text-left transition ${
              !selectedEx
                ? 'border-blue-600 bg-blue-50/70 shadow-sm'
                : 'border-slate-200 bg-white hover:border-blue-300'
            }`}
          >
            <div className="flex items-center justify-between">
              <span className="text-xs font-bold text-blue-600">SANDBOX BROWSER</span>
              <Code2 className="h-4 w-4 text-blue-600" />
            </div>
            <p className="mt-1 text-sm font-extrabold text-slate-900">JavaScript Bebas</p>
            <p className="mt-0.5 text-xs text-slate-500">
              Eksperimen logika, loop, dan fungsi secara instan.
            </p>
          </button>

          {exercises.map((ex) => (
            <button
              key={ex.id}
              type="button"
              onClick={() => selectExercise(ex)}
              className={`w-full rounded-2xl border p-4 text-left transition ${
                selectedEx?.id === ex.id
                  ? 'border-blue-600 bg-blue-50/70 shadow-sm'
                  : 'border-slate-200 bg-white hover:border-blue-300'
              }`}
            >
              <div className="flex items-center justify-between text-[11px] font-bold">
                <span className="uppercase text-amber-600">{ex.language}</span>
                <span className="text-slate-400">{ex.points} poin</span>
              </div>
              <p className="mt-1 text-sm font-extrabold text-slate-900">{ex.title}</p>
              <p className="mt-0.5 line-clamp-2 text-xs text-slate-500">{ex.description}</p>
            </button>
          ))}
        </div>

        {/* Right: Code Editor + Output */}
        <div className="space-y-4 lg:col-span-8">
          {selectedEx && (
            <div className="rounded-2xl border border-slate-200 bg-white p-4">
              <h3 className="text-sm font-extrabold text-slate-900">{selectedEx.title}</h3>
              <p className="mt-1 text-xs leading-relaxed text-slate-600">{selectedEx.description}</p>
            </div>
          )}

          <div className="overflow-hidden rounded-3xl border border-slate-800 bg-[#0d1526] shadow-lg">
            <div className="flex items-center justify-between border-b border-slate-800 px-4 py-3">
              <div className="flex items-center gap-2 text-xs font-bold text-slate-300">
                <Terminal className="h-4 w-4 text-sky-400" />
                <span>{selectedEx ? `${selectedEx.language.toUpperCase()} — Tantangan #${selectedEx.id}` : 'sandbox.js'}</span>
              </div>
              <div className="flex items-center gap-2">
                <button
                  type="button"
                  onClick={() =>
                    onAskDoctor(
                      `Tolong review dan bantu perbaiki kode berikut:\n\n\`\`\`\n${code}\n\`\`\`\n\nOutput/Error terakhir:\n${output || '(belum dijalankan)'}`,
                    )
                  }
                  className="inline-flex items-center gap-1.5 rounded-lg bg-white/10 px-3 py-1.5 text-xs font-bold text-sky-300 transition hover:bg-white/20"
                >
                  <Sparkles className="h-3.5 w-3.5" />
                  Tanya AI Code Doctor
                </button>
                <button
                  type="button"
                  disabled={running}
                  onClick={handleRun}
                  className="inline-flex items-center gap-1.5 rounded-lg bg-emerald-500 px-3.5 py-1.5 text-xs font-extrabold text-slate-950 transition hover:bg-emerald-400 disabled:opacity-50"
                >
                  {running ? (
                    <Loader2 className="h-3.5 w-3.5 animate-spin" />
                  ) : (
                    <Play className="h-3.5 w-3.5" />
                  )}
                  {selectedEx ? 'Submit & Uji' : 'Jalankan'}
                </button>
              </div>
            </div>

            <textarea
              value={code}
              onChange={(e) => setCode(e.target.value)}
              spellCheck={false}
              rows={13}
              className="w-full resize-y bg-transparent p-4 font-mono text-xs leading-relaxed text-slate-100 outline-none"
            />
          </div>

          {/* Output Console */}
          <div className="rounded-2xl border border-slate-200 bg-white p-4 shadow-sm">
            <div className="mb-2 flex items-center justify-between">
              <span className="text-xs font-extrabold uppercase tracking-wider text-slate-500">
                Output Console
              </span>
              {submission && (
                <span
                  className={`inline-flex items-center gap-1 rounded-full px-2.5 py-0.5 text-xs font-bold ${
                    submission.passed_count === submission.total_count
                      ? 'bg-emerald-50 text-emerald-700'
                      : 'bg-amber-50 text-amber-700'
                  }`}
                >
                  <CheckCircle2 className="h-3.5 w-3.5" />
                  {submission.passed_count}/{submission.total_count} Test Lulus •{' '}
                  {submission.execution_time_ms}ms
                </span>
              )}
            </div>
            <pre className="min-h-[84px] overflow-x-auto rounded-xl bg-slate-950 p-3.5 font-mono text-xs leading-relaxed text-emerald-300">
              {output || '// Hasil eksekusi akan muncul di sini...'}
            </pre>
          </div>
        </div>
      </div>
    </div>
  );
}

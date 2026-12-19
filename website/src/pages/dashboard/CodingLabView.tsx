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
import { ActivityHeader } from './ActivityHeader';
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

function runJsInWorker(code: string, timeoutMs = 3000): Promise<string> {
  return new Promise((resolve) => {
    const workerSource = `
      self.onmessage = function(e) {
        const logs = [];
        const pushLog = (prefix, args) => {
          if (logs.length >= 200) return;
          logs.push(prefix + args.map((v) => {
            if (typeof v === 'object' && v !== null) {
              try { return JSON.stringify(v); } catch { return String(v); }
            }
            return String(v);
          }).join(' '));
        };
        const mockConsole = {
          log: (...args) => pushLog('', args),
          warn: (...args) => pushLog('WARN: ', args),
          error: (...args) => pushLog('ERROR: ', args),
        };
        try {
          const fn = new Function('console', e.data);
          fn(mockConsole);
          self.postMessage({ ok: true, output: logs.length > 0 ? logs.join('\\n') : '(Kode selesai dijalankan tanpa console.log)' });
        } catch (err) {
          self.postMessage({ ok: false, output: 'Error: ' + (err && err.message ? err.message : String(err)) });
        }
      };
    `;

    const blob = new Blob([workerSource], { type: 'application/javascript' });
    const url = URL.createObjectURL(blob);
    const worker = new Worker(url);
    let settled = false;

    const cleanup = () => {
      worker.terminate();
      URL.revokeObjectURL(url);
    };

    const timer = window.setTimeout(() => {
      if (settled) return;
      settled = true;
      cleanup();
      resolve(`Timeout: Eksekusi kode melebihi batas ${timeoutMs / 1000} detik (kemungkinan infinite loop).`);
    }, timeoutMs);

    worker.onmessage = (event: MessageEvent<{ ok: boolean; output: string }>) => {
      if (settled) return;
      settled = true;
      window.clearTimeout(timer);
      cleanup();
      resolve(event.data?.output ?? '(Selesai tanpa output)');
    };

    worker.onerror = (event: ErrorEvent) => {
      if (settled) return;
      settled = true;
      window.clearTimeout(timer);
      cleanup();
      resolve(`Error: ${event.message || 'Gagal menjalankan kode di sandbox.'}`);
    };

    worker.postMessage(code);
  });
}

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
        const result = await runJsInWorker(code, 3000);
        setOutput(result);
        const isErr = result.startsWith('Error:') || result.startsWith('Timeout:');
        naraApi
          .triggerCompanionReact({
            event_type: isErr ? 'sandbox_error' : 'sandbox_ok',
            detail: isErr ? result.slice(0, 140) : undefined,
          })
          .catch(() => {});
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
      setSyncMsg('Belum ada konsol terhubung. Pasangkan dulu di menu Perangkat.');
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
    <div className="dash-activity-page">
      <ActivityHeader
        title="Coding Lab"
        description="Coba JavaScript di browser atau pilih tantangan sesuai kelasmu."
        tone="sky"
        icon={Code2}
        action={<button type="button" className="dash-secondary dash-banner-action" onClick={handleSyncConsole}><Cpu size={17} aria-hidden="true" /> Buka mode di konsol</button>}
      />
      {syncMsg && <p className="dash-sync-message" role="status">{syncMsg}</p>}
      <div className="dash-lab-layout">
        <section className="dash-paper dash-lab-picker" aria-labelledby="lab-picker-title">
          <h2 id="lab-picker-title">Pilih latihan</h2>
          <div className="dash-lab-options">
            <button type="button" className="dash-lesson-option" aria-pressed={!selectedEx} disabled={running} onClick={() => selectExercise(null)}>
              <strong>JavaScript bebas</strong><small>Dijalankan di browser</small>
            </button>
            {exercises.map((exercise) => <button key={exercise.id} type="button" className="dash-lesson-option" aria-pressed={selectedEx?.id === exercise.id} disabled={running} onClick={() => selectExercise(exercise)}>
              <strong>{exercise.title}</strong><small>{exercise.language} · {exercise.points} poin</small>
            </button>)}
          </div>
        </section>

        <section className="dash-paper dash-lab-workspace" aria-labelledby="lab-editor-title">
          <header className="dash-lab-toolbar">
            <div><h2 id="lab-editor-title"><Terminal size={19} aria-hidden="true" /> {selectedEx ? selectedEx.title : 'sandbox.js'}</h2>
              {selectedEx && <p>{selectedEx.description}</p>}
            </div>
            <div className="dash-action-row">
              <button type="button" className="dash-secondary" onClick={() => onAskDoctor(`Tolong review dan bantu perbaiki kode berikut:\n\n\`\`\`\n${code}\n\`\`\`\n\nOutput/Error terakhir:\n${output || '(belum dijalankan)'}`)}><Sparkles size={16} aria-hidden="true" /> Tanya Tutor AI</button>
              <button type="button" className="dash-primary" disabled={running} onClick={handleRun}>
                {running ? <Loader2 size={17} className="motion-safe:animate-spin" aria-hidden="true" /> : <Play size={17} aria-hidden="true" />}
                {running ? 'Menjalankan…' : selectedEx ? 'Kirim & Uji' : 'Jalankan'}
              </button>
            </div>
          </header>
          <textarea value={code} onChange={(event) => setCode(event.target.value)} spellCheck={false} rows={13} aria-label="Editor kode" className="dash-lab-editor" />
          <div className="dash-lab-output">
            <div><h3>Hasil eksekusi</h3>{submission && <span data-passed={submission.passed_count === submission.total_count}>
              <CheckCircle2 size={16} aria-hidden="true" /> {submission.passed_count}/{submission.total_count} tes lulus · {submission.execution_time_ms} ms
            </span>}</div>
            <pre aria-live="polite" aria-atomic="true">{running ? 'Menjalankan kode…' : output || 'Hasil akan muncul setelah kode dijalankan.'}</pre>
          </div>
        </section>
      </div>
    </div>
  );
}

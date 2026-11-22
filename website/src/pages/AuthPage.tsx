import { useEffect, useRef, useState } from 'react';
import { motion } from 'motion/react';
import { ArrowLeft, CheckCircle2, Loader2, Server, ShieldCheck } from 'lucide-react';
import { ApiError, getApiBase, naraApi, setApiBase } from '../api/client';
import { LabelInput } from '../components/bencho/LabelInput';
import { BackgroundBeams, DualSpotlight } from '../components/ui/MotionPrimitives';
import type { User } from '../types/nara';

interface AuthPageProps {
  initialMode?: 'login' | 'register';
  onBack: () => void;
  onAuthenticated: (user: User) => void;
}

const LEVELS = [
  { value: 'SD', label: 'SD (Sekolah Dasar)' },
  { value: 'SMP', label: 'SMP (Sekolah Menengah Pertama)' },
  { value: 'SMA', label: 'SMA (Sekolah Menengah Atas)' },
  { value: 'SMK', label: 'SMK (Sekolah Menengah Kejuruan)' },
];

export function AuthPage({ initialMode = 'login', onBack, onAuthenticated }: AuthPageProps) {
  const [mode, setMode] = useState<'login' | 'register'>(initialMode);
  const [name, setName] = useState('');
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [level, setLevel] = useState('SMP');
  const [grade, setGrade] = useState('');
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState('');
  const [success, setSuccess] = useState('');

  // Optional API base override
  const [showApiCfg, setShowApiCfg] = useState(false);
  const [apiUrl, setApiUrl] = useState(() => getApiBase());

  // Google Sign-In
  const [googleClientId, setGoogleClientId] = useState('');
  const googleBtnRef = useRef<HTMLDivElement | null>(null);

  useEffect(() => {
    let active = true;
    naraApi
      .getGoogleConfig()
      .then((cfg) => {
        if (active && cfg?.client_id) {
          setGoogleClientId(cfg.client_id);
        }
      })
      .catch(() => {
        // ignore if server unreachable or google not configured
      });
    return () => {
      active = false;
    };
  }, []);

  useEffect(() => {
    if (!googleClientId || !googleBtnRef.current) return;
    let tries = 0;
    const timer = window.setInterval(() => {
      tries += 1;
      if (window.google?.accounts?.id && googleBtnRef.current) {
        window.clearInterval(timer);
        googleBtnRef.current.innerHTML = '';
        window.google.accounts.id.initialize({
          client_id: googleClientId,
          callback: async (resp) => {
            if (!resp.credential) return;
            setError('');
            setLoading(true);
            try {
              const data = await naraApi.googleLogin(resp.credential);
              const me = data.user || (await naraApi.getMe());
              onAuthenticated(me);
            } catch (err) {
              setError(err instanceof ApiError ? err.detail : 'Login Google gagal.');
            } finally {
              setLoading(false);
            }
          },
        });
        window.google.accounts.id.renderButton(googleBtnRef.current, {
          theme: 'outline',
          size: 'large',
          width: 340,
          text: 'continue_with',
          shape: 'rectangular',
        });
      } else if (tries > 20) {
        window.clearInterval(timer);
      }
    }, 250);
    return () => window.clearInterval(timer);
  }, [googleClientId, onAuthenticated]);

  async function handleSubmit(e: React.FormEvent) {
    e.preventDefault();
    setError('');
    setSuccess('');
    setLoading(true);

    try {
      if (mode === 'register') {
        await naraApi.register({
          name: name.trim(),
          email: email.trim(),
          password,
          education_level: level,
          grade: grade ? Number(grade) : null,
        });
        setSuccess('Akun berhasil dibuat! Silakan masuk dengan email dan kata sandi kamu.');
        setMode('login');
        setPassword('');
      } else {
        const res = await naraApi.login(email.trim(), password);
        const me = res.user || (await naraApi.getMe());
        onAuthenticated(me);
      }
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Terjadi kesalahan saat menghubungi server.');
    } finally {
      setLoading(false);
    }
  }

  function handleSaveApiBase() {
    setApiBase(apiUrl);
    setSuccess(`URL Server API disimpan: ${apiUrl || 'otomatis (origin saat ini)'}`);
    setError('');
  }

  return (
    <div className="relative flex min-h-screen flex-col items-center justify-center overflow-hidden bg-[#040711] px-4 py-10">
      <DualSpotlight />
      <BackgroundBeams />
      <div className="pointer-events-none absolute inset-0 nara-dot-grid opacity-30" />

      <motion.div
        initial={{ opacity: 0, y: 18 }}
        animate={{ opacity: 1, y: 0 }}
        transition={{ duration: 0.45, ease: [0.22, 1, 0.36, 1] }}
        className="relative z-10 w-full max-w-md"
      >
        <button
          type="button"
          onClick={onBack}
          className="mb-5 inline-flex items-center gap-1.5 text-sm font-semibold text-slate-300 transition hover:text-sky-300"
        >
          <ArrowLeft className="h-4 w-4" />
          Kembali ke Beranda
        </button>

        <div className="rounded-3xl border border-white/15 bg-white/95 p-7 shadow-[0_24px_80px_rgba(0,0,0,0.55)] backdrop-blur-xl sm:p-8">
          <div className="mb-6 flex flex-col items-center text-center">
            <img src="/nara-logo-blue.png" alt="NARA" className="mb-3 h-8 w-auto" />
            <h1 className="text-xl font-extrabold text-slate-900">
              {mode === 'login' ? 'Masuk ke Dashboard NARA' : 'Buat Akun Siswa NARA'}
            </h1>
            <p className="mt-1 text-xs text-slate-500">
              Satu akun untuk materi web, latihan kuis, dan konsol fisik ESP32-S3.
            </p>
          </div>

          {/* Tabs */}
          <div className="mb-6 grid grid-cols-2 rounded-xl bg-slate-100 p-1 text-sm font-bold">
            <button
              type="button"
              onClick={() => {
                setMode('login');
                setError('');
              }}
              className={`rounded-lg py-2 transition ${
                mode === 'login' ? 'bg-white text-blue-600 shadow-sm' : 'text-slate-500 hover:text-slate-700'
              }`}
            >
              Masuk
            </button>
            <button
              type="button"
              onClick={() => {
                setMode('register');
                setError('');
                setSuccess('');
              }}
              className={`rounded-lg py-2 transition ${
                mode === 'register' ? 'bg-white text-blue-600 shadow-sm' : 'text-slate-500 hover:text-slate-700'
              }`}
            >
              Daftar Baru
            </button>
          </div>

          {error && (
            <div className="mb-4 rounded-xl border border-rose-200 bg-rose-50 px-3.5 py-2.5 text-xs font-medium text-rose-700">
              {error}
            </div>
          )}

          {success && (
            <div className="mb-4 flex items-start gap-2 rounded-xl border border-emerald-200 bg-emerald-50 px-3.5 py-2.5 text-xs font-medium text-emerald-700">
              <CheckCircle2 className="mt-0.5 h-4 w-4 shrink-0" />
              <span>{success}</span>
            </div>
          )}

          <form onSubmit={handleSubmit} className="space-y-3">
            {mode === 'register' && (
              <LabelInput
                field="Nama"
                label="Nama Lengkap"
                type="text"
                required
                value={name}
                onChange={setName}
                corner={16}
              />
            )}

            <LabelInput
              field="Email"
              label="Email"
              type="email"
              required
              value={email}
              onChange={setEmail}
              corner={16}
            />

            <LabelInput
              field="Password"
              label={mode === 'register' ? 'Kata Sandi (min. 8)' : 'Kata Sandi'}
              type="password"
              required
              minLength={mode === 'register' ? 8 : 1}
              value={password}
              onChange={setPassword}
              corner={16}
            />

            {mode === 'register' && (
              <div className="grid grid-cols-3 gap-3">
                <div className="col-span-2">
                  <label className="mb-1 block text-xs font-bold text-slate-700">
                    Jenjang Pendidikan
                  </label>
                  <select
                    value={level}
                    onChange={(e) => setLevel(e.target.value)}
                    className="w-full rounded-xl border border-slate-300 bg-white px-3 py-2.5 text-sm outline-none transition focus:border-blue-500 focus:ring-2 focus:ring-blue-500/20"
                  >
                    {LEVELS.map((l) => (
                      <option key={l.value} value={l.value}>
                        {l.label}
                      </option>
                    ))}
                  </select>
                </div>
                <div>
                  <label className="mb-1 block text-xs font-bold text-slate-700">Kelas</label>
                  <input
                    type="number"
                    min={1}
                    max={12}
                    value={grade}
                    onChange={(e) => setGrade(e.target.value)}
                    placeholder="Opsional"
                    className="w-full rounded-xl border border-slate-300 px-3 py-2.5 text-sm outline-none transition focus:border-blue-500 focus:ring-2 focus:ring-blue-500/20"
                  />
                </div>
              </div>
            )}

            <button
              type="submit"
              disabled={loading}
              className="flex w-full items-center justify-center gap-2 rounded-xl bg-blue-600 py-3 text-sm font-bold text-white shadow-md shadow-blue-600/20 transition hover:bg-blue-700 disabled:opacity-60"
            >
              {loading && <Loader2 className="h-4 w-4 animate-spin" />}
              {mode === 'login' ? 'Masuk ke Dashboard' : 'Daftar Akun Siswa'}
            </button>
          </form>

          {googleClientId && (
            <div className="mt-5">
              <div className="relative my-4 flex items-center justify-center">
                <span className="w-full border-t border-slate-200" />
                <span className="bg-white px-3 text-[11px] font-semibold text-slate-400">atau</span>
                <span className="w-full border-t border-slate-200" />
              </div>
              <div ref={googleBtnRef} className="flex justify-center" />
            </div>
          )}

          {/* Collapsible Server URL Config */}
          <div className="mt-6 border-t border-slate-100 pt-4">
            <button
              type="button"
              onClick={() => setShowApiCfg((s) => !s)}
              className="flex items-center gap-1.5 text-xs font-semibold text-slate-400 transition hover:text-slate-600"
            >
              <Server className="h-3.5 w-3.5" />
              {showApiCfg ? 'Sembunyikan pengaturan server' : 'Pengaturan Server API'}
            </button>
            {showApiCfg && (
              <div className="mt-2.5 flex gap-2">
                <input
                  type="url"
                  value={apiUrl}
                  onChange={(e) => setApiUrl(e.target.value)}
                  placeholder="https://nara.my.id atau http://localhost:8000"
                  className="flex-1 rounded-lg border border-slate-300 px-2.5 py-1.5 font-mono text-xs outline-none focus:border-blue-500"
                />
                <button
                  type="button"
                  onClick={handleSaveApiBase}
                  className="rounded-lg bg-slate-800 px-3 py-1.5 text-xs font-bold text-white hover:bg-slate-900"
                >
                  Simpan
                </button>
              </div>
            )}
          </div>
        </div>

        <p className="mt-4 flex items-center justify-center gap-1.5 text-xs text-slate-400">
          <ShieldCheck className="h-3.5 w-3.5 text-emerald-400" />
          Autentikasi aman JWT • Data tersinkron ke server NARA
        </p>
      </motion.div>
    </div>
  );
}

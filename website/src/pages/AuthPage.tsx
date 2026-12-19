import { useEffect, useRef, useState } from 'react';
import {
  ArrowLeft,
  ArrowRight,
  CheckCircle2,
  Eye,
  EyeOff,
  Loader2,
} from 'lucide-react';
import { ApiError, naraApi } from '../api/client';
import type { User } from '../types/nara';
import './auth-page.css';

interface AuthPageProps {
  initialMode?: 'login' | 'register';
  onBack: () => void;
  onAuthenticated: (user: User) => void;
}

const LEVELS = [
  { value: 'SD', label: 'SD', full: 'Sekolah Dasar', grades: [1, 2, 3, 4, 5, 6] },
  { value: 'SMP', label: 'SMP', full: 'Menengah Pertama', grades: [7, 8, 9] },
  { value: 'SMA', label: 'SMA', full: 'Menengah Atas', grades: [10, 11, 12] },
  { value: 'SMK', label: 'SMK', full: 'Kejuruan', grades: [10, 11, 12] },
];

export function AuthPage({ initialMode = 'login', onBack, onAuthenticated }: AuthPageProps) {
  const [mode, setMode] = useState<'login' | 'register'>(initialMode);
  const [name, setName] = useState('');
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [showPass, setShowPass] = useState(false);
  const [level, setLevel] = useState('SMP');
  const [grade, setGrade] = useState('7');
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState('');
  const [success, setSuccess] = useState('');

  const registering = mode === 'register';
  const selectedLevel = LEVELS.find((item) => item.value === level) ?? LEVELS[1];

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
          width: Math.min(400, googleBtnRef.current.clientWidth || 256),
          text: 'continue_with',
          shape: 'rect',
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
      if (registering) {
        if (!name.trim()) {
          setError('Masukkan nama lengkapmu.');
          return;
        }
        if (!grade) {
          setError('Silakan pilih kelas terlebih dahulu.');
          return;
        }
        await naraApi.register({
          name: name.trim(),
          email: email.trim(),
          password,
          education_level: level,
          grade: Number(grade),
        });
        setSuccess('Akun berhasil dibuat. Silakan masuk dengan email dan kata sandi kamu.');
        setMode('login');
        setPassword('');
        setShowPass(false);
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

  function switchMode() {
    setMode(registering ? 'login' : 'register');
    setError('');
    setSuccess('');
    setShowPass(false);
  }

  return (
    <div className="auth-page">
      <header className="auth-top">
        <button type="button" className="auth-back" onClick={onBack}><ArrowLeft size={18} aria-hidden="true" /> Beranda</button>
        <img src="/nara-logo-white.png" alt="NARA" width="89" height="26" />
      </header>
      <main className="auth-main">
        <aside className="auth-art" aria-label="Belajar dengan NARA">
          <div className="auth-art-copy">
            <h2>{registering ? <>Belajar bareng<br />NARA.</> : <>Lanjutkan<br />belajarmu.</>}</h2>
            <p>{registering ? 'Materi koding dan AI sesuai jenjang sekolahmu.' : 'Buka materi, latihan, dan progres dari akunmu.'}</p>
          </div>
          <div className="auth-art-stage" aria-hidden="true">
            <img src="/nara-mascot-v2.webp" alt="" width="650" height="650" />
            <span className="auth-art-pixels"><i /><i /><i /><i /></span>
          </div>
        </aside>

        <section className="auth-panel" aria-labelledby="auth-title">
          <div className="auth-panel-heading">
            <div>
              <h1 id="auth-title">{registering ? 'Buat akun NARA' : 'Masuk ke NARA'}</h1>
              <p>{registering ? 'Pilih kelas agar materi sesuai denganmu.' : 'Masuk untuk membuka materi dan progresmu.'}</p>
            </div>
            <img src="/nara-mascot-v2.webp" alt="" width="650" height="650" className="auth-panel-mascot" />
          </div>

          {error && <p className="auth-notice auth-error" role="alert">{error}</p>}
          {success && <p className="auth-notice auth-success" role="status"><CheckCircle2 size={19} aria-hidden="true" /> {success}</p>}

          <form className="auth-form" onSubmit={handleSubmit} aria-busy={loading}>
            {registering && <div className="auth-field">
              <label htmlFor="auth-name">Nama lengkap</label>
              <input id="auth-name" name="name" autoComplete="name" type="text" required value={name} onChange={(e) => setName(e.target.value)} />
            </div>}
            <div className="auth-field">
              <label htmlFor="auth-email">Email</label>
              <input id="auth-email" name="email" autoComplete={registering ? 'email' : 'username'} type="email" required value={email} onChange={(e) => setEmail(e.target.value)} />
            </div>
            <div className="auth-field">
              <label htmlFor="auth-password">Kata sandi</label>
              <div className="auth-password">
                <input id="auth-password" name="password" autoComplete={registering ? 'new-password' : 'current-password'} type={showPass ? 'text' : 'password'} required minLength={registering ? 8 : 1} maxLength={72} aria-describedby={registering ? 'auth-password-note' : undefined} value={password} onChange={(e) => setPassword(e.target.value)} />
                <button type="button" onClick={() => setShowPass((value) => !value)} aria-label={showPass ? 'Sembunyikan kata sandi' : 'Lihat kata sandi'}>
                  {showPass ? <EyeOff size={18} aria-hidden="true" /> : <Eye size={18} aria-hidden="true" />}
                </button>
              </div>
              {registering && <span className="auth-hint" id="auth-password-note">Minimal 8 karakter.</span>}
            </div>

            {registering && <div className="auth-school" data-level={selectedLevel.value}>
              <fieldset className="auth-choices">
                <legend>Jenjang sekolah</legend>
                <div className="auth-levels">
                  {LEVELS.map((item) => (
                    <label key={item.value} title={item.full}>
                      <input type="radio" name="jenjang" value={item.value} checked={level === item.value} onChange={() => {
                        setLevel(item.value);
                        if (!item.grades.includes(Number(grade))) setGrade(String(item.grades[0]));
                      }} />
                      <span>{item.label}</span>
                    </label>
                  ))}
                </div>
              </fieldset>
              <fieldset className="auth-choices">
                <legend>Kelas</legend>
                <div className="auth-grades">
                  {selectedLevel.grades.map((item) => (
                    <label key={item}>
                      <input type="radio" name="kelas" value={item} checked={grade === String(item)} onChange={() => setGrade(String(item))} />
                      <span>{item}</span>
                    </label>
                  ))}
                </div>
              </fieldset>
            </div>}

            <button type="submit" className="auth-submit" disabled={loading}>
              {loading && <Loader2 size={17} className="auth-spinner" aria-hidden="true" />}
              {loading ? 'Memproses…' : registering ? 'Buat akun' : 'Masuk'}
              {!loading && <ArrowRight size={18} aria-hidden="true" />}
            </button>
          </form>

          {googleClientId && <div className="auth-google">
            <p>atau</p>
            <div ref={googleBtnRef} className="auth-google-slot" />
          </div>}
          <p className="auth-switch">
            {registering ? 'Sudah punya akun?' : 'Belum punya akun?'}{' '}
            <button type="button" onClick={switchMode} disabled={loading}>{registering ? 'Masuk' : 'Daftar'}</button>
          </p>
        </section>
      </main>
    </div>
  );
}

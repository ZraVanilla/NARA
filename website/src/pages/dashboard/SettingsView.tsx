import { useEffect, useState } from 'react';
import {
  Activity,
  CheckCircle2,
  Copy,
  KeyRound,
  Loader2,
  Plus,
  RefreshCw,
  Save,
  Server,
  Trash2,
} from 'lucide-react';
import { ApiError, getApiBase, naraApi, setApiBase } from '../../api/client';
import type { PersonalAccessToken, SystemHealth, User } from '../../types/nara';

interface SettingsViewProps {
  user: User;
  onUserUpdated: (user: User) => void;
}

const LEVELS = ['SD', 'SMP', 'SMA', 'SMK'];

export function SettingsView({ user, onUserUpdated }: SettingsViewProps) {
  const [name, setName] = useState(user.name);
  const [level, setLevel] = useState(user.education_level || 'SD');
  const [grade, setGrade] = useState(user.grade ? String(user.grade) : '');
  const [saving, setSaving] = useState(false);
  const [msg, setMsg] = useState('');
  const [err, setErr] = useState('');

  // Server API override
  const [apiUrl, setApiUrl] = useState(() => getApiBase());

  // PAT
  const [tokens, setTokens] = useState<PersonalAccessToken[]>([]);
  const [tokenName, setTokenName] = useState('');
  const [newTokenSecret, setNewTokenSecret] = useState('');
  const [creatingToken, setCreatingToken] = useState(false);

  // System Health Monitor
  const [health, setHealth] = useState<SystemHealth | null>(null);
  const [loadingHealth, setLoadingHealth] = useState(false);

  async function refreshHealth() {
    setLoadingHealth(true);
    try {
      const h = await naraApi.getSystemHealth();
      setHealth(h);
    } catch {
      setHealth(null);
    } finally {
      setLoadingHealth(false);
    }
  }

  useEffect(() => {
    naraApi
      .listTokens()
      .then((res) => setTokens(res || []))
      .catch(() => {});
    refreshHealth();
  }, []);

  async function handleSaveProfile(e: React.FormEvent) {
    e.preventDefault();
    setSaving(true);
    setMsg('');
    setErr('');
    try {
      const updated = await naraApi.updateMe({
        name: name.trim(),
        education_level: level,
        grade: grade ? Number(grade) : null,
      });
      onUserUpdated(updated);
      setMsg('Profil akun berhasil diperbarui!');
    } catch (error) {
      setErr(error instanceof ApiError ? error.detail : 'Gagal memperbarui profil.');
    } finally {
      setSaving(false);
    }
  }

  async function handleCreateToken(e: React.FormEvent) {
    e.preventDefault();
    if (!tokenName.trim()) return;
    setCreatingToken(true);
    setErr('');
    try {
      const created = await naraApi.createToken(tokenName.trim());
      setNewTokenSecret(created.token);
      setTokenName('');
      const refreshed = await naraApi.listTokens();
      setTokens(refreshed || []);
    } catch (error) {
      setErr(error instanceof ApiError ? error.detail : 'Gagal membuat token akses.');
    } finally {
      setCreatingToken(false);
    }
  }

  async function handleRevoke(id: number) {
    try {
      await naraApi.revokeToken(id);
      setTokens((prev) => prev.filter((t) => t.id !== id));
    } catch {
      setErr('Gagal mencabut token.');
    }
  }

  return (
    <div className="mx-auto max-w-3xl space-y-6">
      <div>
        <h1 className="text-2xl font-extrabold text-white">Pengaturan Akun &amp; Token</h1>
        <p className="text-sm text-slate-400">
          Sesuaikan jenjang pendidikan agar materi &amp; soal otomatis cocok, serta kelola token integrasi.
        </p>
      </div>

      {msg && (
        <div className="flex items-center gap-2 rounded-2xl border border-emerald-400/25 bg-emerald-500/10 px-4 py-3 text-sm font-medium text-emerald-300">
          <CheckCircle2 className="h-4 w-4" />
          {msg}
        </div>
      )}
      {err && (
        <div className="rounded-2xl border border-rose-400/25 bg-rose-500/10 px-4 py-3 text-sm font-medium text-rose-300">
          {err}
        </div>
      )}

      {/* Profile Form */}
      <form
        onSubmit={handleSaveProfile}
        className="space-y-4 rounded-3xl border border-white/[0.09] bg-[#112866] p-6 shadow-sm"
      >
        <h2 className="text-base font-extrabold text-white">Profil Siswa</h2>
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1 block text-xs font-bold text-slate-300">Nama Lengkap</label>
            <input
              type="text"
              required
              value={name}
              onChange={(e) => setName(e.target.value)}
              className="w-full rounded-xl border border-white/[0.14] px-3.5 py-2.5 text-sm outline-none focus:border-blue-500"
            />
          </div>
          <div>
            <label className="mb-1 block text-xs font-bold text-slate-300">Email</label>
            <input
              type="email"
              disabled
              value={user.email}
              className="w-full rounded-xl border border-white/[0.09] bg-[#08163D] px-3.5 py-2.5 text-sm text-slate-400"
            />
          </div>
          <div>
            <label className="mb-1 block text-xs font-bold text-slate-300">Jenjang Pendidikan</label>
            <select
              value={level}
              onChange={(e) => setLevel(e.target.value)}
              className="w-full rounded-xl border border-white/[0.14] bg-[#112866] px-3.5 py-2.5 text-sm outline-none focus:border-blue-500"
            >
              {LEVELS.map((l) => (
                <option key={l} value={l}>
                  {l}
                </option>
              ))}
            </select>
          </div>
          <div>
            <label className="mb-1 block text-xs font-bold text-slate-300">Kelas</label>
            <input
              type="number"
              min={1}
              max={12}
              value={grade}
              onChange={(e) => setGrade(e.target.value)}
              placeholder="Contoh: 8"
              className="w-full rounded-xl border border-white/[0.14] px-3.5 py-2.5 text-sm outline-none focus:border-blue-500"
            />
          </div>
        </div>

        <button
          type="submit"
          disabled={saving}
          className="inline-flex items-center gap-2 rounded-xl bg-blue-600 px-5 py-2.5 text-xs font-bold text-white transition hover:bg-blue-700 disabled:opacity-60"
        >
          {saving ? <Loader2 className="h-4 w-4 animate-spin" /> : <Save className="h-4 w-4" />}
          Simpan Perubahan
        </button>
      </form>

      {/* Personal Access Tokens */}
      <div className="space-y-4 rounded-3xl border border-white/[0.09] bg-[#112866] p-6 shadow-sm">
        <div className="flex items-center gap-2">
          <KeyRound className="h-5 w-5 text-blue-400" />
          <h2 className="text-base font-extrabold text-white">Personal Access Tokens (PAT)</h2>
        </div>
        <p className="text-xs text-slate-400">
          Gunakan token ini untuk menghubungkan ekstensi VS Code atau aplikasi desktop NARA.
        </p>

        <form onSubmit={handleCreateToken} className="flex flex-col gap-2 sm:flex-row">
          <input
            type="text"
            value={tokenName}
            onChange={(e) => setTokenName(e.target.value)}
            placeholder="Nama token (mis. VS Code Laptop)"
            className="flex-1 rounded-xl border border-white/[0.14] px-3.5 py-2 text-sm outline-none focus:border-blue-500"
          />
          <button
            type="submit"
            disabled={creatingToken || !tokenName.trim()}
            className="inline-flex items-center justify-center gap-1.5 rounded-xl bg-slate-900 px-4 py-2 text-xs font-bold text-white hover:bg-slate-800 disabled:opacity-50"
          >
            <Plus className="h-4 w-4" />
            Buat Token
          </button>
        </form>

        {newTokenSecret && (
          <div className="rounded-2xl border border-amber-400/25 bg-amber-500/10 p-4">
            <p className="text-xs font-bold text-amber-300">
              Salin token sekarang — hanya ditampilkan sekali:
            </p>
            <div className="mt-2 flex items-center gap-2">
              <code className="flex-1 overflow-x-auto rounded-lg bg-[#112866] px-3 py-2 font-mono text-xs text-slate-100">
                {newTokenSecret}
              </code>
              <button
                type="button"
                onClick={() => navigator.clipboard?.writeText(newTokenSecret)}
                className="rounded-lg bg-amber-600 p-2 text-white hover:bg-amber-700"
                title="Salin"
              >
                <Copy className="h-4 w-4" />
              </button>
            </div>
          </div>
        )}

        <div className="divide-y divide-white/[0.06]">
          {tokens.length === 0 ? (
            <p className="py-3 text-xs text-slate-400">Belum ada token aktif.</p>
          ) : (
            tokens.map((t) => (
              <div key={t.id} className="flex items-center justify-between py-3 text-xs">
                <div>
                  <p className="font-bold text-slate-100">{t.name}</p>
                  <p className="font-mono text-slate-400">
                    {t.prefix}••• • dibuat {new Date(t.created_at).toLocaleDateString('id-ID')}
                  </p>
                </div>
                <button
                  type="button"
                  onClick={() => handleRevoke(t.id)}
                  className="inline-flex items-center gap-1 rounded-lg border border-rose-400/25 px-2.5 py-1.5 font-bold text-rose-600 hover:bg-rose-500/15"
                >
                  <Trash2 className="h-3.5 w-3.5" />
                  Cabut
                </button>
              </div>
            ))
          )}
        </div>
      </div>

      {/* System Health Monitor */}
      <div className="space-y-4 rounded-3xl border border-white/[0.09] bg-[#112866] p-6 shadow-sm">
        <div className="flex items-center justify-between gap-2">
          <div className="flex items-center gap-2">
            <Activity className="h-5 w-5 text-emerald-600" />
            <h2 className="text-base font-extrabold text-white">System Health Monitor</h2>
          </div>
          <button
            type="button"
            onClick={refreshHealth}
            disabled={loadingHealth}
            className="inline-flex items-center gap-1.5 rounded-xl border border-white/[0.09] px-3 py-1.5 text-xs font-bold text-slate-300 hover:bg-white/[0.06]"
          >
            <RefreshCw className={`h-3.5 w-3.5 ${loadingHealth ? 'animate-spin' : ''}`} />
            Cek Ulang
          </button>
        </div>

        {health ? (
          <div className="space-y-3">
            <div className="grid gap-3 sm:grid-cols-3">
              {[
                {
                  name: 'PostgreSQL',
                  ok: health.services.database.ok,
                  sub:
                    health.services.database.latency_ms != null
                      ? `${health.services.database.latency_ms} ms`
                      : 'Offline',
                },
                {
                  name: 'Redis Cache',
                  ok: health.services.redis.ok,
                  sub:
                    health.services.redis.latency_ms != null
                      ? `${health.services.redis.latency_ms} ms`
                      : 'Offline',
                },
                {
                  name: 'HiveMQ MQTT',
                  ok: health.services.mqtt.ok,
                  sub: `${health.services.mqtt.host}:${health.services.mqtt.port}`,
                },
              ].map((svc) => (
                <div
                  key={svc.name}
                  className="rounded-2xl border border-white/[0.09] bg-[#08163D]/70 p-3.5 text-xs"
                >
                  <div className="flex items-center justify-between">
                    <span className="font-bold text-slate-100">{svc.name}</span>
                    <span
                      className={`rounded-full px-2 py-0.5 text-[10px] font-extrabold uppercase ${
                        svc.ok
                          ? 'bg-emerald-500/15 text-emerald-300'
                          : 'bg-rose-500/15 text-rose-300'
                      }`}
                    >
                      {svc.ok ? 'Online' : 'Down'}
                    </span>
                  </div>
                  <p className="mt-1 font-mono text-[11px] text-slate-400">{svc.sub}</p>
                </div>
              ))}
            </div>
            <div className="flex flex-wrap gap-3 rounded-2xl border border-white/[0.06] bg-[#08163D] px-4 py-3 text-xs text-slate-300">
              <span>
                AI: <strong>{health.ai.provider}</strong> ({health.ai.model}) •{' '}
                {health.ai.primary_key_count} key
              </span>
              <span>•</span>
              <span>
                Materi: <strong>{health.stats.materials}</strong> • Soal:{' '}
                <strong>{health.stats.questions}</strong>
              </span>
              <span>•</span>
              <span>
                Konsol Online:{' '}
                <strong>
                  {health.stats.devices_online}/{health.stats.devices_total}
                </strong>
              </span>
              <span>•</span>
              <span>
                Cache TTS: <strong>{health.storage.tts_cache_mb} MB</strong> ({health.storage.tts_cache_files} file)
              </span>
            </div>
          </div>
        ) : (
          <p className="text-xs text-slate-400">
            {loadingHealth ? 'Memeriksa kesehatan server...' : 'Data health belum tersedia.'}
          </p>
        )}
      </div>

      {/* API Endpoint Override */}
      <div className="space-y-3 rounded-3xl border border-white/[0.09] bg-[#112866] p-6 shadow-sm">
        <div className="flex items-center gap-2">
          <Server className="h-5 w-5 text-slate-300" />
          <h2 className="text-base font-extrabold text-white">Server API NARA</h2>
        </div>
        <div className="flex flex-col gap-2 sm:flex-row">
          <input
            type="url"
            value={apiUrl}
            onChange={(e) => setApiUrl(e.target.value)}
            placeholder="Kosongkan untuk otomatis (origin saat ini)"
            className="flex-1 rounded-xl border border-white/[0.14] px-3.5 py-2 font-mono text-xs outline-none focus:border-blue-500"
          />
          <button
            type="button"
            onClick={() => {
              setApiBase(apiUrl);
              setMsg('URL Server API diperbarui.');
            }}
            className="rounded-xl border border-white/[0.14] px-4 py-2 text-xs font-bold text-slate-200 hover:bg-white/[0.06]"
          >
            Terapkan
          </button>
        </div>
      </div>
    </div>
  );
}

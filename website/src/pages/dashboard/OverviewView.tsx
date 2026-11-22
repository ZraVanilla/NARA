import { useEffect, useState } from 'react';
import {
  ArrowRight,
  Award,
  BookOpen,
  Cpu,
  Flame,
  Loader2,
  Mic,
  Radio,
  Sparkles,
  Trophy,
  Zap,
} from 'lucide-react';
import { naraApi } from '../../api/client';
import type { DashboardTab, Device, LeaderboardEntry, ProgressSummary, User } from '../../types/nara';

interface OverviewViewProps {
  user: User;
  devices: Device[];
  onNavigate: (tab: DashboardTab) => void;
}

export function OverviewView({ user, devices, onNavigate }: OverviewViewProps) {
  const [summary, setSummary] = useState<ProgressSummary | null>(null);
  const [leaderboard, setLeaderboard] = useState<LeaderboardEntry[]>([]);
  const [loading, setLoading] = useState(true);

  useEffect(() => {
    let active = true;
    Promise.all([
      naraApi.getProgressSummary().catch(() => null),
      naraApi.getLeaderboard(5).catch(() => []),
    ])
      .then(([sumRes, lbRes]) => {
        if (!active) return;
        if (sumRes) setSummary(sumRes);
        setLeaderboard(lbRes || []);
      })
      .finally(() => {
        if (active) setLoading(false);
      });
    return () => {
      active = false;
    };
  }, []);

  const onlineDevice = devices.find((d) => d.status?.toLowerCase() === 'online');
  const activeDevice = onlineDevice || devices[0] || null;
  const pct =
    summary && summary.total_materials > 0
      ? Math.round((summary.completed / summary.total_materials) * 100)
      : 0;

  return (
    <div className="space-y-6">
      {/* Greeting Banner */}
      <div className="nara-navy-glow relative overflow-hidden rounded-3xl p-6 text-white shadow-lg sm:p-8">
        <div className="relative z-10 flex flex-col justify-between gap-5 md:flex-row md:items-center">
          <div>
            <div className="mb-2 inline-flex flex-wrap items-center gap-2 rounded-full bg-white/10 px-3 py-1 text-xs font-bold text-sky-300">
              <span>Jenjang {user.education_level || 'SD'}</span>
              {user.grade && <span>• Kelas {user.grade}</span>}
              <span>• Level {summary?.level ?? 1} ({summary?.rank_title || 'Pemula Koding'})</span>
              <span className="inline-flex items-center gap-1 text-amber-300">
                <Sparkles className="h-3 w-3" />
                {summary?.xp ?? 0} XP
              </span>
            </div>
            <h1 className="text-2xl font-extrabold sm:text-3xl">
              Halo, {user.name.split(' ')[0]}! Siap belajar hari ini?
            </h1>
            <p className="mt-1.5 max-w-xl text-sm text-slate-300">
              Lanjutkan materi Koding &amp; AI atau hubungkan konsol NARA ESP32-S3 untuk belajar
              langsung dari layar handheld.
            </p>
          </div>
          <div className="flex flex-wrap gap-2.5">
            <button
              type="button"
              onClick={() => onNavigate('belajar')}
              className="inline-flex items-center gap-2 rounded-xl bg-blue-600 px-4 py-2.5 text-sm font-bold text-white shadow-md transition hover:bg-blue-500"
            >
              Mulai Belajar
              <ArrowRight className="h-4 w-4" />
            </button>
            <button
              type="button"
              onClick={() => onNavigate('devices')}
              className="inline-flex items-center gap-2 rounded-xl border border-white/20 bg-white/10 px-4 py-2.5 text-sm font-bold text-white transition hover:bg-white/20"
            >
              <Cpu className="h-4 w-4" />
              {activeDevice ? 'Kelola Konsol' : 'Pairing Konsol'}
            </button>
          </div>
        </div>
      </div>

      {/* 4 KPI Cards */}
      <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-4">
        <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
          <div className="flex items-center justify-between">
            <span className="text-xs font-bold text-slate-500">Materi Selesai</span>
            <div className="rounded-lg bg-blue-50 p-2 text-blue-600">
              <BookOpen className="h-4 w-4" />
            </div>
          </div>
          <p className="mt-3 text-2xl font-extrabold text-slate-900">
            {loading ? '—' : `${summary?.completed ?? 0} / ${summary?.total_materials ?? 0}`}
          </p>
          <div className="mt-2 h-1.5 w-full overflow-hidden rounded-full bg-slate-100">
            <div className="h-full rounded-full bg-blue-600 transition-all" style={{ width: `${pct}%` }} />
          </div>
        </div>

        <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
          <div className="flex items-center justify-between">
            <span className="text-xs font-bold text-slate-500">Rata-rata Skor</span>
            <div className="rounded-lg bg-emerald-50 p-2 text-emerald-600">
              <Award className="h-4 w-4" />
            </div>
          </div>
          <p className="mt-3 text-2xl font-extrabold text-slate-900">
            {loading
              ? '—'
              : summary?.average_score != null
                ? `${Math.round(summary.average_score)}%`
                : 'Belum ada'}
          </p>
          <p className="mt-1 text-xs text-slate-500">Dari latihan &amp; evaluasi</p>
        </div>

        <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
          <div className="flex items-center justify-between">
            <span className="text-xs font-bold text-slate-500">Streak Belajar</span>
            <div className="rounded-lg bg-amber-50 p-2 text-amber-600">
              <Flame className="h-4 w-4" />
            </div>
          </div>
          <p className="mt-3 text-2xl font-extrabold text-slate-900">
            {loading ? '—' : `${summary?.streak ?? 0} Hari`}
          </p>
          <p className="mt-1 text-xs text-slate-500">Pertahankan konsistensi harian!</p>
        </div>

        <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
          <div className="flex items-center justify-between">
            <span className="text-xs font-bold text-slate-500">Konsol NARA</span>
            <div
              className={`rounded-lg p-2 ${
                onlineDevice ? 'bg-emerald-50 text-emerald-600' : 'bg-slate-100 text-slate-500'
              }`}
            >
              <Radio className="h-4 w-4" />
            </div>
          </div>
          <p className="mt-3 text-lg font-extrabold text-slate-900">
            {onlineDevice ? 'Terhubung (Online)' : activeDevice ? 'Terpasang (Offline)' : 'Belum Terhubung'}
          </p>
          <p className="mt-1 truncate text-xs text-slate-500">
            {activeDevice
              ? `${activeDevice.device_id} • Mode ${activeDevice.mode}`
              : 'Pair lewat kode 6-digit di Device Hub'}
          </p>
        </div>
      </div>

      {/* Bottom 2 columns: Progress by Subject + Quick Actions */}
      <div className="grid gap-6 lg:grid-cols-12">
        <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm lg:col-span-7">
          <h2 className="text-base font-extrabold text-slate-900">Progres per Topik</h2>
          <p className="mt-0.5 text-xs text-slate-500">
            Ringkasan pencapaian materi berdasarkan mata pelajaran.
          </p>

          {loading ? (
            <div className="flex items-center justify-center py-10 text-slate-400">
              <Loader2 className="h-5 w-5 animate-spin" />
            </div>
          ) : summary && Object.keys(summary.by_subject || {}).length > 0 ? (
            <div className="mt-5 space-y-4">
              {Object.entries(summary.by_subject).map(([subj, info]) => {
                const spct = info.total > 0 ? Math.round((info.completed / info.total) * 100) : 0;
                return (
                  <div key={subj}>
                    <div className="mb-1.5 flex items-center justify-between text-xs font-bold">
                      <span className="capitalize text-slate-700">{subj}</span>
                      <span className="text-slate-500">
                        {info.completed}/{info.total} ({spct}%)
                      </span>
                    </div>
                    <div className="h-2 w-full overflow-hidden rounded-full bg-slate-100">
                      <div
                        className="h-full rounded-full bg-blue-600 transition-all"
                        style={{ width: `${spct}%` }}
                      />
                    </div>
                  </div>
                );
              })}
            </div>
          ) : (
            <div className="mt-6 rounded-xl border border-dashed border-slate-200 bg-slate-50 p-6 text-center">
              <p className="text-sm font-semibold text-slate-700">Belum ada progres belajar</p>
              <p className="mt-1 text-xs text-slate-500">
                Buka menu Belajar dan selesaikan materi pertamamu untuk mulai mencatat progres.
              </p>
              <button
                type="button"
                onClick={() => onNavigate('belajar')}
                className="mt-3 rounded-lg bg-blue-600 px-3.5 py-2 text-xs font-bold text-white hover:bg-blue-700"
              >
                Jelajahi Materi
              </button>
            </div>
          )}
        </div>

        <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm lg:col-span-5">
          <h2 className="text-base font-extrabold text-slate-900">Akses Cepat</h2>
          <p className="mt-0.5 text-xs text-slate-500">Langsung lompat ke aktivitas utama.</p>
          <div className="mt-4 space-y-2.5">
            {[
              {
                tab: 'latihan' as DashboardTab,
                title: 'Mulai Kuis Latihan',
                desc: 'Uji pemahaman + pembahasan & video YouTube',
                icon: Zap,
                cls: 'bg-emerald-50 text-emerald-600',
              },
              {
                tab: 'tutor' as DashboardTab,
                title: 'Tanya AI Tutor',
                desc: 'Chat, suara bahasa Indonesia, atau upload foto soal',
                icon: Mic,
                cls: 'bg-rose-50 text-rose-600',
              },
              {
                tab: 'devices' as DashboardTab,
                title: 'Hubungkan Konsol 6-Digit',
                desc: 'Pairing layar ILI9488 & kontrol mode jarak jauh',
                icon: Cpu,
                cls: 'bg-blue-50 text-blue-600',
              },
            ].map((item) => {
              const Icon = item.icon;
              return (
                <button
                  key={item.tab}
                  type="button"
                  onClick={() => onNavigate(item.tab)}
                  className="flex w-full items-center gap-3.5 rounded-xl border border-slate-200 p-3.5 text-left transition hover:border-blue-300 hover:bg-blue-50/40"
                >
                  <div className={`rounded-xl p-2.5 ${item.cls}`}>
                    <Icon className="h-4 w-4" />
                  </div>
                  <div className="min-w-0 flex-1">
                    <p className="text-sm font-bold text-slate-900">{item.title}</p>
                    <p className="truncate text-xs text-slate-500">{item.desc}</p>
                  </div>
                  <ArrowRight className="h-4 w-4 text-slate-400" />
                </button>
              );
            })}
          </div>
        </div>
      </div>

      {/* Gamification: Badges & Leaderboard */}
      <div className="grid gap-6 lg:grid-cols-12">
        <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm lg:col-span-7">
          <div className="flex flex-wrap items-center justify-between gap-2">
            <div>
              <h2 className="text-base font-extrabold text-slate-900">Lencana Pencapaian</h2>
              <p className="mt-0.5 text-xs text-slate-500">
                XP tersinkron otomatis dari Belajar, Latihan, Coding Lab &amp; Konsol NARA.
              </p>
            </div>
            <span className="rounded-full bg-amber-50 px-3 py-1 text-xs font-extrabold text-amber-700">
              Level {summary?.level ?? 1} • {summary?.xp ?? 0}/{summary?.next_level_xp ?? 100} XP
            </span>
          </div>
          <div className="mt-3 h-2 w-full overflow-hidden rounded-full bg-slate-100">
            <div
              className="h-full rounded-full bg-gradient-to-r from-blue-600 to-amber-500 transition-all"
              style={{ width: `${Math.min(100, (summary?.xp ?? 0) % 100)}%` }}
            />
          </div>
          <div className="mt-4 grid gap-2.5 sm:grid-cols-2">
            {(summary?.badges || []).map((b) => (
              <div
                key={b.id}
                className={`rounded-xl border p-3 text-xs transition ${
                  b.unlocked
                    ? 'border-amber-200 bg-amber-50/60 text-slate-900'
                    : 'border-slate-200 bg-slate-50/70 text-slate-400 opacity-75'
                }`}
              >
                <div className="flex items-center justify-between gap-2">
                  <span className="font-extrabold">{b.title}</span>
                  <span className="text-[10px] font-bold uppercase">
                    {b.unlocked ? 'Terbuka' : 'Terkunci'}
                  </span>
                </div>
                <p className="mt-0.5 text-[11px]">{b.description}</p>
              </div>
            ))}
          </div>
        </div>

        <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm lg:col-span-5">
          <div className="flex items-center gap-2">
            <Trophy className="h-4 w-4 text-amber-500" />
            <h2 className="text-base font-extrabold text-slate-900">Papan Peringkat XP</h2>
          </div>
          <p className="mt-0.5 text-xs text-slate-500">Siswa paling aktif di ekosistem NARA.</p>
          <div className="mt-4 space-y-2">
            {leaderboard.length === 0 ? (
              <p className="py-4 text-xs text-slate-400">Belum ada data peringkat.</p>
            ) : (
              leaderboard.map((entry) => (
                <div
                  key={entry.user_id}
                  className={`flex items-center justify-between rounded-xl border px-3.5 py-2.5 text-xs ${
                    entry.is_me
                      ? 'border-blue-300 bg-blue-50/70 font-bold text-blue-900'
                      : 'border-slate-200 bg-white text-slate-700'
                  }`}
                >
                  <div className="flex items-center gap-2.5">
                    <span className="flex h-6 w-6 items-center justify-center rounded-full bg-slate-900 text-[11px] font-extrabold text-white">
                      {entry.rank}
                    </span>
                    <div>
                      <p className="font-bold">
                        {entry.name} {entry.is_me ? '(Kamu)' : ''}
                      </p>
                      <p className="text-[10px] text-slate-500">
                        {entry.education_level || 'Umum'} • Lv.{entry.level}
                      </p>
                    </div>
                  </div>
                  <span className="font-mono font-extrabold text-amber-600">{entry.xp} XP</span>
                </div>
              ))
            )}
          </div>
        </div>
      </div>
    </div>
  );
}

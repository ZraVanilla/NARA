import { useEffect, useState } from 'react';
import {
  ArrowRight,
  Award,
  BookOpen,
  Code2,
  Cpu,
  Flame,
  Mic,
  Trophy,
  Zap,
} from 'lucide-react';
import { naraApi } from '../../api/client';
import type { DashboardTab, Device, LeaderboardEntry, MaterialItem, ProgressSummary, User } from '../../types/nara';

interface OverviewViewProps {
  user: User;
  devices: Device[];
  onNavigate: (tab: DashboardTab) => void;
  onContinue: (materialId: number | null) => void;
}

export function OverviewView({ user, devices, onNavigate, onContinue }: OverviewViewProps) {
  const [summary, setSummary] = useState<ProgressSummary | null>(null);
  const [leaderboard, setLeaderboard] = useState<LeaderboardEntry[]>([]);
  const [loading, setLoading] = useState(true);
  const [nextLesson, setNextLesson] = useState<{ material: MaterialItem; started: boolean } | null>(null);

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

  useEffect(() => {
    if (!user.education_level) return;
    let active = true;
    const level = user.education_level.split('-')[0];
    const educationLevel = user.grade ? `${level}-${user.grade}` : user.education_level;
    Promise.all([
      naraApi.getMaterials({ education_level: educationLevel, page_size: 100 }),
      naraApi.getProgressList(),
    ]).then(([materials, progress]) => {
      if (!active) return;
      const available = new Map(materials.items.map((material) => [material.id, material]));
      const inProgress = progress.items.find((item) => !item.completed && available.has(item.material_id));
      const completed = new Set(progress.items.filter((item) => item.completed).map((item) => item.material_id));
      const material = inProgress
        ? available.get(inProgress.material_id)
        : materials.items.find((item) => !completed.has(item.id));
      setNextLesson(material ? { material, started: !!inProgress } : null);
    }).catch(() => {
      if (active) setNextLesson(null);
    });
    return () => { active = false; };
  }, [user.education_level, user.grade]);

  const onlineDevice = devices.find((d) => d.status?.toLowerCase() === 'online');
  const activeDevice = onlineDevice || devices[0] || null;
  const completed = summary?.completed ?? 0;
  const total = summary?.total_materials ?? 0;
  const xp = summary?.xp;
  const xpGoal = summary?.next_level_xp;
  const xpFloor = typeof xpGoal === 'number' ? Math.max(0, xpGoal - 100) : 0;
  const lessonLabel = nextLesson?.started ? 'Lanjut belajar' : nextLesson ? 'Mulai materi' : 'Lihat materi';

  return (
    <div className="dash-overview">
      <section className="dash-lesson-hero" aria-labelledby="dash-greeting">
        <div className="dash-lesson-copy">
          <h1 id="dash-greeting">Halo, {user.name.trim().split(/\s+/)[0] || 'Siswa'}!</h1>
          {user.education_level && <p className="dash-grade-label">{user.education_level.split('-')[0]}{user.grade ? ` · Kelas ${user.grade}` : ''}</p>}
          {nextLesson ? <>
            <p className="dash-lesson-label">{nextLesson.started ? 'Materi belum selesai' : 'Materi berikutnya'}</p>
            <h2>{nextLesson.material.title}</h2>
          </> : <p className="dash-lesson-label">Pilih materi koding dan AI sesuai kelasmu.</p>}
          <button type="button" className="dash-primary" onClick={() => onContinue(nextLesson?.material.id ?? null)}>
            {lessonLabel}<ArrowRight size={18} aria-hidden="true" />
          </button>
        </div>
        <div className="dash-lesson-art" aria-hidden="true">
          <img src="/nara-mascot-v2.webp" alt="" width="650" height="650" />
        </div>
      </section>

      <dl className="dash-metrics" aria-label="Ringkasan belajar">
        <div className="dash-metric" data-tone="sky">
          <dt><BookOpen size={18} aria-hidden="true" /> Materi selesai</dt>
          <dd>{summary ? <>{completed}<span> / {total}</span></> : '—'}</dd>
          {total > 0 && <progress max={total} value={Math.min(completed, total)} aria-label="Progres materi" />}
        </div>
        <div className="dash-metric" data-tone="mint">
          <dt><Award size={18} aria-hidden="true" /> Rata-rata skor</dt>
          <dd>{summary?.average_score != null ? `${Math.round(summary.average_score)}%` : '—'}</dd>
        </div>
        <div className="dash-metric" data-tone="peach">
          <dt><Flame size={18} aria-hidden="true" /> Streak belajar</dt>
          <dd>{summary ? <>{summary.streak} <span>hari</span></> : '—'}</dd>
        </div>
      </dl>

      <section aria-labelledby="dash-shortcuts">
        <h2 className="dash-section-title" id="dash-shortcuts">Pilih aktivitasmu</h2>
        <div className="dash-shortcuts">
          {[
            { tab: 'latihan', title: 'Latihan', note: 'Kuis dan pembahasan', icon: Zap, tone: 'lilac' },
            { tab: 'tutor', title: 'Tutor AI', note: 'Tanya lewat teks, suara, atau foto', icon: Mic, tone: 'mint' },
            { tab: 'coding', title: 'Coding Lab', note: 'Tulis dan uji kode', icon: Code2, tone: 'sky' },
          ].map(({ tab, title, note, icon: Icon, tone }) => (
            <button key={tab} type="button" className="dash-shortcut" data-tone={tone} onClick={() => onNavigate(tab as DashboardTab)}>
              <Icon size={20} aria-hidden="true" />
              <span><strong>{title}</strong><small>{note}</small></span>
              <ArrowRight size={17} aria-hidden="true" />
            </button>
          ))}
        </div>
      </section>

      <div className="dash-detail-grid">
        <section className="dash-paper" aria-labelledby="dash-progress-title">
          <h2 id="dash-progress-title">Progres per topik</h2>
          {loading ? <p role="status">Memuat progres…</p> : summary && Object.keys(summary.by_subject || {}).length > 0 ? (
            <ul className="dash-progress-list">
              {Object.entries(summary.by_subject).map(([subject, info]) => (
                <li key={subject}>
                  <div><strong>{subject}</strong><span>{info.completed}/{info.total} selesai</span></div>
                  <progress max={Math.max(info.total, 1)} value={Math.min(info.completed, info.total)} aria-label={`Progres ${subject}`} />
                </li>
              ))}
            </ul>
          ) : summary ? (
            <div className="dash-empty-progress">
              <p>Belum ada progres. Selesaikan satu materi untuk mulai mencatatnya.</p>
              <button type="button" className="dash-text-action" onClick={() => onNavigate('belajar')}>Jelajahi materi <ArrowRight size={15} aria-hidden="true" /></button>
            </div>
          ) : <p>Progres belum bisa dimuat.</p>}
        </section>
        <section className="dash-paper dash-device-card" aria-labelledby="dash-device-title">
          <h2 id="dash-device-title"><Cpu size={20} aria-hidden="true" /> Konsol NARA</h2>
          <p>{onlineDevice ? `${onlineDevice.device_id} terhubung.` : activeDevice ? `${activeDevice.device_id} sedang offline.` : 'Pasangkan konsol dengan kode 6 digit.'}</p>
          <button type="button" className="dash-text-action" onClick={() => onNavigate('devices')}>{activeDevice ? 'Kelola perangkat' : 'Hubungkan konsol'} <ArrowRight size={15} aria-hidden="true" /></button>
        </section>
        <section className="dash-paper" aria-labelledby="dash-achievements-title">
          <h2 id="dash-achievements-title">Lencana pencapaian</h2>
          {summary && typeof xp === 'number' && <div className="dash-xp">
            <p>Level {summary.level ?? 1}{summary.rank_title && ` · ${summary.rank_title}`} <strong>{xp} XP{xpGoal ? ` / ${xpGoal} XP` : ''}</strong></p>
            {xpGoal && <progress max={xpGoal - xpFloor} value={Math.min(xpGoal, Math.max(xpFloor, xp)) - xpFloor} aria-label="XP menuju level berikutnya" />}
          </div>}
          {(summary?.badges?.length ?? 0) > 0 ? <ul className="dash-badge-list">
            {summary?.badges?.map((badge) => <li key={badge.id} data-unlocked={badge.unlocked}>
              <strong>{badge.title}</strong><span>{badge.unlocked ? 'Terbuka' : 'Terkunci'}</span><p>{badge.description}</p>
            </li>)}
          </ul> : <p>{loading ? 'Memuat lencana…' : 'Belum ada data lencana.'}</p>}
        </section>
        <section className="dash-paper" aria-labelledby="dash-leaderboard-title">
          <h2 id="dash-leaderboard-title"><Trophy size={20} aria-hidden="true" /> Peringkat XP</h2>
          {leaderboard.length > 0 ? <ol className="dash-ranking">
            {leaderboard.map((entry) => <li key={entry.user_id} data-current={entry.is_me}>
              <span>{entry.rank}</span><strong>{entry.name}{entry.is_me && ' (Kamu)'}<small>{entry.education_level || 'Umum'} · Level {entry.level}</small></strong><b>{entry.xp} XP</b>
            </li>)}
          </ol> : <p>{loading ? 'Memuat peringkat…' : 'Belum ada data peringkat.'}</p>}
        </section>
      </div>
    </div>
  );
}

import { useEffect, useMemo, useRef, useState } from 'react';
import {
  ArrowRight,
  BookOpen,
  CheckCircle2,
  Cpu,
  Layers,
  Loader2,
  Puzzle,
  Search,
  Square,
  ThumbsUp,
  Volume2,
  X,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import { BookShelf } from '../../components/study/BookShelf';
import { StudyModesPanel, type StudyModeTab } from '../../components/study/StudyModesPanel';
import type {
  Device,
  MaterialDetail,
  MaterialItem,
  MaterialStudyKit,
  User,
} from '../../types/nara';

interface BelajarViewProps {
  user: User;
  devices: Device[];
  initialMaterialId: number | null;
  onAskTutor: (prompt: string) => void;
}

const LEVEL_FILTERS = ['SEMUA', 'SD', 'SMP', 'SMA', 'SMK'];

export function BelajarView({ user, devices, initialMaterialId, onAskTutor }: BelajarViewProps) {
  const userLevel = user.education_level?.split('-')[0];
  const [levelFilter, setLevelFilter] = useState<string>(userLevel || 'SEMUA');
  const [requestedMaterial, setRequestedMaterial] = useState(initialMaterialId);
  const [search, setSearch] = useState('');
  const [statusFilter, setStatusFilter] = useState<'all' | 'unfinished' | 'done'>('all');
  const [materials, setMaterials] = useState<MaterialItem[]>([]);
  const [completedIds, setCompletedIds] = useState<Set<number>>(new Set());
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState('');

  // Reader modal & interactive study modes
  const [selected, setSelected] = useState<MaterialDetail | null>(null);
  const [studyKit, setStudyKit] = useState<MaterialStudyKit | null>(null);
  const [loadingKit, setLoadingKit] = useState(false);
  const [studyTab, setStudyTab] = useState<StudyModeTab>('read');
  const [loadingDetail, setLoadingDetail] = useState(false);
  const [marking, setMarking] = useState(false);
  const [syncMsg, setSyncMsg] = useState('');
  const [speaking, setSpeaking] = useState(false);
  const audioRef = useRef<HTMLAudioElement | null>(null);
  const audioUrlRef = useRef<string | null>(null);

  function stopSpeaking() {
    if (audioRef.current) {
      audioRef.current.pause();
      audioRef.current = null;
    }
    if (audioUrlRef.current) {
      URL.revokeObjectURL(audioUrlRef.current);
      audioUrlRef.current = null;
    }
    if ('speechSynthesis' in window) {
      window.speechSynthesis.cancel();
    }
    setSpeaking(false);
  }

  useEffect(() => {
    return () => stopSpeaking();
  }, []);

  useEffect(() => {
    let active = true;
    setLoading(true);
    setError('');
    Promise.all([
      naraApi.getMaterials({
        education_level: levelFilter === 'SEMUA'
          ? undefined
          : levelFilter === userLevel && user.grade ? `${levelFilter}-${user.grade}` : levelFilter,
        page_size: 100,
      }),
      naraApi.getProgressList().catch(() => ({ total: 0, items: [] })),
    ])
      .then(([matRes, progRes]) => {
        if (!active) return;
        setMaterials(matRes.items || []);
        setCompletedIds(
          new Set((progRes.items || []).filter((p) => p.completed).map((p) => p.material_id)),
        );
      })
      .catch((err) => {
        if (active) {
          setError(err instanceof ApiError ? err.detail : 'Gagal memuat daftar materi.');
        }
      })
      .finally(() => {
        if (active) setLoading(false);
      });
    return () => {
      active = false;
    };
  }, [levelFilter, user.grade, userLevel]);

  const filtered = useMemo(() => {
    const q = search.trim().toLowerCase();
    return materials.filter((material) => {
      const completed = completedIds.has(material.id);
      if (statusFilter === 'done' && !completed) return false;
      if (statusFilter === 'unfinished' && completed) return false;
      return [material.title, material.subject, material.summary, material.keywords]
        .some((text) => text?.toLowerCase().includes(q));
    });
  }, [materials, search, statusFilter, completedIds]);

  useEffect(() => {
    if (requestedMaterial === null) return;
    let active = true;
    setLoadingDetail(true);
    setError('');
    setSyncMsg('');
    setStudyTab('read');
    setStudyKit(null);

    naraApi.getMaterial(requestedMaterial).then((detail) => {
      if (!active) return;
      setSelected(detail);
      setLoadingKit(true);
      naraApi.startProgress(detail.id).catch(() => {});
      naraApi.getMaterialStudyKit(detail.id)
        .then((kit) => { if (active) setStudyKit(kit); })
        .catch(() => {})
        .finally(() => { if (active) setLoadingKit(false); });
    }).catch((err) => {
      if (!active) return;
      setError(err instanceof ApiError ? err.detail : 'Gagal membuka isi materi.');
      setLoadingDetail(false);
      setRequestedMaterial(null);
    }).finally(() => {
      if (active) setLoadingDetail(false);
    });

    return () => { active = false; };
  }, [requestedMaterial]);

  function openMaterial(item: MaterialItem) {
    stopSpeaking();
    setRequestedMaterial(item.id);
  }

  function closeMaterial() {
    stopSpeaking();
    setSelected(null);
    setStudyKit(null);
    setRequestedMaterial(null);
  }

  async function handleReadAloud() {
    if (!selected) return;
    if (speaking) {
      stopSpeaking();
      return;
    }
    const text =
      studyKit?.audio_script ||
      `${selected.title}. ${selected.summary || ''} ${selected.content.slice(0, 900)}`;
    setSpeaking(true);
    setSyncMsg('Membacakan materi...');
    try {
      const blob = await naraApi.textToSpeech(text.slice(0, 1200));
      const url = URL.createObjectURL(blob);
      audioUrlRef.current = url;
      const audio = new Audio(url);
      audioRef.current = audio;
      audio.onended = () => {
        stopSpeaking();
        setSyncMsg('');
      };
      audio.onerror = () => {
        stopSpeaking();
        setSyncMsg('');
      };
      await audio.play();
    } catch {
      if ('speechSynthesis' in window) {
        window.speechSynthesis.cancel();
        const utter = new SpeechSynthesisUtterance(text.slice(0, 1200));
        utter.lang = 'id-ID';
        utter.rate = 0.98;
        utter.onend = () => {
          setSpeaking(false);
          setSyncMsg('');
        };
        utter.onerror = () => {
          setSpeaking(false);
          setSyncMsg('');
        };
        window.speechSynthesis.speak(utter);
      } else {
        setSpeaking(false);
        setSyncMsg('Browser tidak mendukung pemutaran suara.');
      }
    }
  }

  async function handleSpeakOnConsole() {
    const dev = devices[0];
    if (!dev || !selected) {
      setSyncMsg('Belum ada konsol terhubung. Hubungkan dulu di menu Perangkat.');
      return;
    }
    const snippet = (
      studyKit?.audio_script || `${selected.title}. ${selected.summary || selected.content}`
    ).slice(0, 320);
    try {
      await naraApi.sendDeviceCommand(dev.device_id, 'speak', { text: snippet });
      setSyncMsg(`Konsol ${dev.device_id} sedang membacakan ringkasan materi!`);
    } catch {
      setSyncMsg('Gagal mengirim suara materi ke konsol.');
    }
  }

  async function handleMarkComplete(materialId: number) {
    setMarking(true);
    try {
      await naraApi.startProgress(materialId).catch(() => {});
      await naraApi.updateProgress(materialId, { completed: true });
      setCompletedIds((prev) => new Set(prev).add(materialId));
      setSyncMsg('Materi ditandai selesai! Progres kamu sudah diperbarui.');
    } catch {
      setSyncMsg('Gagal menyimpan status selesai.');
    } finally {
      setMarking(false);
    }
  }

  async function handleSendToConsole() {
    const dev = devices[0];
    if (!dev) {
      setSyncMsg('Belum ada konsol terhubung. Hubungkan dulu di menu Perangkat.');
      return;
    }
    try {
      await naraApi.sendDeviceCommand(dev.device_id, 'set_mode', { mode: 'learning' });
      setSyncMsg(`Mode Belajar dikirim ke konsol ${dev.device_id}!`);
    } catch {
      setSyncMsg('Gagal mengirim mode ke konsol.');
    }
  }

  return (
    <div className="dash-library">
      <header className="dash-library-intro">
        <div>
          <h1>Materi Belajar</h1>
          <p>Baca, dengarkan, atau ulangi materi dengan flashcard.</p>
        </div>
        <div className="dash-library-art" aria-hidden="true"><BookOpen /></div>
      </header>

      <BookShelf level={userLevel} />

      <div className="dash-library-controls">
        <div className="dash-library-toolbar">
          <label className="dash-material-search">
            <Search size={19} aria-hidden="true" />
            <span className="sr-only">Cari materi</span>
            <input type="search" placeholder="Cari judul atau topik" value={search} onChange={(event) => setSearch(event.target.value)} />
          </label>
          <label className="dash-status-select">
            <span>Status</span>
            <select value={statusFilter} onChange={(event) => {
              const status = event.target.value;
              if (status === 'all' || status === 'unfinished' || status === 'done') setStatusFilter(status);
            }}>
              <option value="all">Semua status</option>
              <option value="unfinished">Belum selesai</option>
              <option value="done">Selesai</option>
            </select>
          </label>
        </div>
        <div className="dash-library-levels" role="group" aria-label="Jenjang materi">
          {LEVEL_FILTERS.map((lv) => (
            <button key={lv} type="button" data-level={lv} aria-pressed={levelFilter === lv} onClick={() => setLevelFilter(lv)}>
              {lv === 'SEMUA' ? 'Semua jenjang' : lv === userLevel && user.grade ? `${lv} · Kelas ${user.grade}` : lv}
            </button>
          ))}
        </div>
      </div>

      {error && <p className="dash-library-error" role="alert">{error}</p>}
      {loading ? <p className="dash-library-message" role="status"><Loader2 size={19} className="motion-safe:animate-spin" aria-hidden="true" /> Memuat materi…</p> : filtered.length === 0 ? (
        <div className="dash-library-message"><BookOpen size={22} aria-hidden="true" />
          <div><strong>{error ? 'Materi belum bisa dimuat' : 'Tidak ada materi yang cocok'}</strong><p>{error ? 'Ganti jenjang untuk mencoba memuat kembali.' : 'Coba kata kunci, jenjang, atau status lain.'}</p></div>
        </div>
      ) : (
        <section aria-labelledby="dash-material-count">
          <h2 className="dash-section-title" id="dash-material-count">{filtered.length} materi</h2>
          <div className="dash-material-grid">
            {filtered.map((material) => {
              const done = completedIds.has(material.id);
              return (
                <button key={material.id} type="button" data-level={material.education_level.split('-')[0]} className="dash-material-card" onClick={() => openMaterial(material)}>
                  <div className="dash-material-band"><BookOpen size={21} aria-hidden="true" />
                    <span>{material.education_level.split('-')[0]} · Kelas {material.grade}</span>
                    {done && <span className="dash-done"><CheckCircle2 size={15} aria-hidden="true" /> Selesai</span>}
                  </div>
                  <div className="dash-material-copy">
                    <span className="dash-material-subject">{material.subject}</span>
                    <strong>{material.title}</strong>
                    {material.summary && <span className="dash-material-summary">{material.summary}</span>}
                    <span className="dash-material-action">Baca materi <ArrowRight size={16} aria-hidden="true" /></span>
                  </div>
                </button>
              );
            })}
          </div>
        </section>
      )}

      {loadingDetail && <div role="status" className="fixed inset-0 z-50 flex items-center justify-center bg-slate-900/50 backdrop-blur-xs">
        <div className="dash-loading-card"><Loader2 size={20} className="motion-safe:animate-spin" aria-hidden="true" /> Membuka materi…</div>
      </div>}

      {selected && (
        <dialog
          ref={(dialog) => { if (dialog && !dialog.open) dialog.showModal(); }}
          aria-labelledby="material-reader-title"
          onCancel={(event) => { event.preventDefault(); closeMaterial(); }}
          className="dash-reader fixed inset-0 m-0 h-full max-h-none w-full max-w-none items-center justify-center bg-transparent p-3 sm:p-5 backdrop:bg-slate-900/60 backdrop:backdrop-blur-xs open:flex"
        >
          <div className="dash-reader-panel">
            <header className="dash-reader-heading" data-level={selected.education_level.split('-')[0]}>
              <div><p>{selected.education_level.split('-')[0]} · Kelas {selected.grade} · {selected.subject}</p><h2 id="material-reader-title">{selected.title}</h2></div>
              <button type="button" aria-label="Tutup materi" autoFocus onClick={closeMaterial}><X size={21} aria-hidden="true" /></button>
            </header>
            <div className="dash-reader-modes" role="group" aria-label="Mode belajar">
              {[
                { id: 'read' as const, label: 'Baca', icon: BookOpen },
                { id: 'flashcard' as const, label: 'Flashcard', icon: Layers },
                { id: 'truefalse' as const, label: 'Benar / Salah', icon: ThumbsUp },
                { id: 'cloze' as const, label: 'Lengkapi Kalimat', icon: Puzzle },
              ].map(({ id, label, icon: Icon }) => (
                <button key={id} type="button" aria-pressed={studyTab === id} onClick={() => setStudyTab(id)}><Icon size={16} aria-hidden="true" /> {label}</button>
              ))}
              <button type="button" className="dash-reader-audio" aria-pressed={speaking} onClick={handleReadAloud}>
                {speaking ? <Square size={16} aria-hidden="true" /> : <Volume2 size={16} aria-hidden="true" />}
                {speaking ? 'Hentikan suara' : 'Bacakan Materi'}
              </button>
            </div>
            <div className="dash-reader-content" data-mode={studyTab}>
              {studyTab === 'read' ? <div className="dash-reader-text">{selected.content}</div> : <StudyModesPanel mode={studyTab} kit={studyKit} loading={loadingKit} />}
            </div>
            <footer className="dash-reader-footer">
              {syncMsg && <p role="status">{syncMsg}</p>}
              <div className="dash-reader-actions">
                <button type="button" onClick={() => onAskTutor(`Jelaskan konsep utama dari materi “${selected.title}” dengan satu contoh untuk jenjang ${selected.education_level}.`)}>Tanya Tutor AI</button>
                <button type="button" onClick={handleSpeakOnConsole}><Volume2 size={15} aria-hidden="true" /> Bacakan di Konsol</button>
                <button type="button" onClick={handleSendToConsole}><Cpu size={15} aria-hidden="true" /> Buka di Konsol</button>
                <button type="button" className="dash-primary" disabled={marking || completedIds.has(selected.id)} onClick={() => handleMarkComplete(selected.id)}>
                  <CheckCircle2 size={16} aria-hidden="true" /> {completedIds.has(selected.id) ? 'Sudah Selesai' : 'Tandai Selesai'}
                </button>
              </div>
            </footer>
          </div>
        </dialog>
      )}
    </div>
  );
}

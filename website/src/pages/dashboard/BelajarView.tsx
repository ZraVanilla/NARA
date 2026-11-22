import { useEffect, useMemo, useState } from 'react';
import {
  BookOpen,
  CheckCircle2,
  Cpu,
  Loader2,
  X,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import { Search as BenchoSearch } from '../../components/bencho/Search';
import type { Device, MaterialDetail, MaterialItem, User } from '../../types/nara';

interface BelajarViewProps {
  user: User;
  devices: Device[];
}

const LEVEL_FILTERS = ['SEMUA', 'SD', 'SMP', 'SMA', 'SMK'];

export function BelajarView({ user, devices }: BelajarViewProps) {
  const [levelFilter, setLevelFilter] = useState<string>(user.education_level || 'SEMUA');
  const [search, setSearch] = useState('');
  const [materials, setMaterials] = useState<MaterialItem[]>([]);
  const [completedIds, setCompletedIds] = useState<Set<number>>(new Set());
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState('');

  // Reader modal
  const [selected, setSelected] = useState<MaterialDetail | null>(null);
  const [loadingDetail, setLoadingDetail] = useState(false);
  const [marking, setMarking] = useState(false);
  const [syncMsg, setSyncMsg] = useState('');

  useEffect(() => {
    let active = true;
    setLoading(true);
    setError('');
    Promise.all([
      naraApi.getMaterials({
        education_level: levelFilter === 'SEMUA' ? undefined : levelFilter,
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
  }, [levelFilter]);

  const filtered = useMemo(() => {
    const q = search.trim().toLowerCase();
    if (!q) return materials;
    return materials.filter(
      (m) =>
        m.title.toLowerCase().includes(q) ||
        m.subject.toLowerCase().includes(q) ||
        (m.summary || '').toLowerCase().includes(q) ||
        (m.keywords || '').toLowerCase().includes(q),
    );
  }, [materials, search]);

  async function openMaterial(item: MaterialItem) {
    setLoadingDetail(true);
    setSyncMsg('');
    try {
      const detail = await naraApi.getMaterial(item.id);
      setSelected(detail);
      naraApi.startProgress(item.id).catch(() => {});
    } catch (err) {
      setError(err instanceof ApiError ? err.detail : 'Gagal membuka isi materi.');
    } finally {
      setLoadingDetail(false);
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
      setSyncMsg('Belum ada konsol terhubung. Hubungkan dulu di menu Device Hub.');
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
    <div className="space-y-6">
      <div className="flex flex-col justify-between gap-4 sm:flex-row sm:items-end">
        <div>
          <h1 className="text-2xl font-extrabold text-slate-900">Mode Belajar — Kurikulum KKA</h1>
          <p className="text-sm text-slate-500">
            Baca materi resmi SD–SMK dan sinkronkan progres belajar antara web &amp; konsol.
          </p>
        </div>

        <div className="flex justify-end">
          <BenchoSearch
            value={search}
            onChange={setSearch}
            placeholder="Cari judul atau topik..."
            width={260}
          />
        </div>
      </div>

      {/* Level Filter Pills */}
      <div className="flex flex-wrap gap-2">
        {LEVEL_FILTERS.map((lv) => (
          <button
            key={lv}
            type="button"
            onClick={() => setLevelFilter(lv)}
            className={`rounded-xl px-4 py-2 text-xs font-bold transition ${
              levelFilter === lv
                ? 'bg-blue-600 text-white shadow-sm'
                : 'border border-slate-200 bg-white text-slate-600 hover:bg-slate-50'
            }`}
          >
            {lv === 'SEMUA' ? 'Semua Jenjang' : lv}
          </button>
        ))}
      </div>

      {error && (
        <div className="rounded-2xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-700">
          {error}
        </div>
      )}

      {loading ? (
        <div className="flex items-center justify-center py-16 text-slate-400">
          <Loader2 className="h-6 w-6 animate-spin" />
        </div>
      ) : filtered.length === 0 ? (
        <div className="rounded-3xl border border-dashed border-slate-300 bg-white p-10 text-center">
          <BookOpen className="mx-auto mb-3 h-8 w-8 text-slate-300" />
          <p className="text-sm font-bold text-slate-700">Tidak ada materi yang cocok</p>
          <p className="mt-1 text-xs text-slate-500">
            Coba ubah filter jenjang atau kata kunci pencarian.
          </p>
        </div>
      ) : (
        <div className="grid gap-4 sm:grid-cols-2 xl:grid-cols-3">
          {filtered.map((m) => {
            const done = completedIds.has(m.id);
            return (
              <button
                key={m.id}
                type="button"
                onClick={() => openMaterial(m)}
                className="group flex flex-col justify-between rounded-2xl border border-slate-200 bg-white p-5 text-left shadow-sm transition hover:-translate-y-0.5 hover:border-blue-300 hover:shadow-md"
              >
                <div>
                  <div className="mb-3 flex items-center justify-between gap-2">
                    <span className="rounded-lg bg-blue-50 px-2.5 py-1 text-[11px] font-bold text-blue-700">
                      {m.education_level} • Kelas {m.grade}
                    </span>
                    {done && (
                      <span className="inline-flex items-center gap-1 rounded-full bg-emerald-50 px-2 py-0.5 text-[11px] font-bold text-emerald-700">
                        <CheckCircle2 className="h-3.5 w-3.5" />
                        Selesai
                      </span>
                    )}
                  </div>
                  <h3 className="text-base font-extrabold text-slate-900 group-hover:text-blue-600">
                    {m.title}
                  </h3>
                  {m.summary && (
                    <p className="mt-2 line-clamp-3 text-xs leading-relaxed text-slate-600">
                      {m.summary}
                    </p>
                  )}
                </div>

                <div className="mt-4 flex items-center justify-between border-t border-slate-100 pt-3 text-xs">
                  <span className="font-semibold capitalize text-slate-400">{m.subject}</span>
                  <span className="font-bold text-blue-600">Baca Materi →</span>
                </div>
              </button>
            );
          })}
        </div>
      )}

      {/* Loading overlay when opening detail */}
      {loadingDetail && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-slate-900/40 backdrop-blur-xs">
          <div className="rounded-2xl bg-white p-5 shadow-xl">
            <Loader2 className="h-6 w-6 animate-spin text-blue-600" />
          </div>
        </div>
      )}

      {/* Material Reader Modal */}
      {selected && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-slate-900/60 p-4 backdrop-blur-xs">
          <div className="flex max-h-[88vh] w-full max-w-3xl flex-col overflow-hidden rounded-3xl bg-white shadow-2xl">
            <div className="flex items-start justify-between gap-4 border-b border-slate-200 px-6 py-5">
              <div>
                <div className="mb-1.5 flex items-center gap-2">
                  <span className="rounded-md bg-blue-50 px-2.5 py-0.5 text-xs font-bold text-blue-700">
                    {selected.education_level}
                  </span>
                  <span className="text-xs font-semibold capitalize text-slate-400">
                    {selected.subject}
                  </span>
                </div>
                <h2 className="text-xl font-extrabold text-slate-900">{selected.title}</h2>
              </div>
              <button
                type="button"
                onClick={() => setSelected(null)}
                className="rounded-xl p-2 text-slate-400 transition hover:bg-slate-100 hover:text-slate-700"
              >
                <X className="h-5 w-5" />
              </button>
            </div>

            <div className="flex-1 overflow-y-auto px-6 py-5">
              <div className="whitespace-pre-wrap text-sm leading-relaxed text-slate-700">
                {selected.content}
              </div>
            </div>

            <div className="flex flex-wrap items-center justify-between gap-3 border-t border-slate-200 bg-slate-50 px-6 py-4">
              <div className="text-xs font-semibold text-emerald-700">{syncMsg}</div>
              <div className="flex flex-wrap gap-2.5">
                <button
                  type="button"
                  onClick={handleSendToConsole}
                  className="inline-flex items-center gap-1.5 rounded-xl border border-slate-300 bg-white px-4 py-2 text-xs font-bold text-slate-700 hover:bg-slate-100"
                >
                  <Cpu className="h-3.5 w-3.5" />
                  Buka di Konsol
                </button>
                <button
                  type="button"
                  disabled={marking || completedIds.has(selected.id)}
                  onClick={() => handleMarkComplete(selected.id)}
                  className="inline-flex items-center gap-1.5 rounded-xl bg-emerald-600 px-4 py-2 text-xs font-bold text-white transition hover:bg-emerald-700 disabled:opacity-60"
                >
                  <CheckCircle2 className="h-3.5 w-3.5" />
                  {completedIds.has(selected.id) ? 'Sudah Selesai' : 'Tandai Selesai'}
                </button>
              </div>
            </div>
          </div>
        </div>
      )}
    </div>
  );
}

import { type CSSProperties, type ReactNode, useEffect, useRef, useState } from 'react';
import { BookOpen, ChevronLeft, ChevronRight, ExternalLink, Loader2, X, ZoomIn, ZoomOut } from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import type { BookCatalogItem } from '../../types/nara';

interface BookPage {
  number: number;
  url: string;
  aspect: number;
}

interface BookReaderProps {
  book: BookCatalogItem;
  cover: ReactNode;
  onClose: () => void;
}

export function BookReader({ book, cover, onClose }: BookReaderProps) {
  const dialog = useRef<HTMLDialogElement>(null);
  const stage = useRef<HTMLDivElement>(null);
  const current = useRef<BookPage | null>(null);
  const urls = useRef(new Set<string>());
  const touch = useRef<{ x: number; y: number } | null>(null);
  const [total, setTotal] = useState(0);
  const [requested, setRequested] = useState(1);
  const [page, setPage] = useState<BookPage | null>(null);
  const [turn, setTurn] = useState<{ page: BookPage; direction: 'forward' | 'back' } | null>(null);
  const [jump, setJump] = useState('1');
  const [zoomed, setZoomed] = useState(false);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState('');
  const [attempt, setAttempt] = useState(0);

  useEffect(() => {
    const modal = dialog.current;
    modal?.showModal();
    const ownedUrls = urls.current;
    return () => {
      modal?.close();
      ownedUrls.forEach((url) => URL.revokeObjectURL(url));
      ownedUrls.clear();
    };
  }, []);

  useEffect(() => {
    const controller = new AbortController();
    async function loadPage() {
      let url: string | undefined;
      try {
        if (!total) {
          const { page_count } = await naraApi.getBook(book.id, controller.signal);
          if (!controller.signal.aborted) setTotal(page_count);
          return;
        }
        const blob = await naraApi.getBookPage(book.id, requested, controller.signal);
        if (controller.signal.aborted) return;
        url = URL.createObjectURL(blob);
        urls.current.add(url);
        const image = new Image();
        image.src = url;
        await image.decode();
        if (controller.signal.aborted) return;
        const prior = current.current;
        if (prior && prior.number !== requested && !window.matchMedia('(prefers-reduced-motion: reduce)').matches) {
          setTurn({ page: prior, direction: requested > prior.number ? 'forward' : 'back' });
        }
        const next = { number: requested, url, aspect: image.naturalWidth / image.naturalHeight };
        current.current = next;
        setPage(next);
        setJump(String(requested));
        if (stage.current) stage.current.scrollTop = 0;
        setLoading(false);
      } catch (failure) {
        if (url) {
          URL.revokeObjectURL(url);
          urls.current.delete(url);
        }
        if (!controller.signal.aborted) {
          setError(failure instanceof ApiError ? failure.detail : 'Halaman gagal dimuat.');
          setLoading(false);
        }
      }
    }
    void loadPage();
    return () => controller.abort();
  }, [book.id, requested, total, attempt]);

  useEffect(() => {
    for (const url of urls.current) {
      if (url !== page?.url && url !== turn?.page.url) {
        URL.revokeObjectURL(url);
        urls.current.delete(url);
      }
    }
  }, [page, turn]);

  useEffect(() => {
    if (!turn) return;
    const timer = window.setTimeout(() => setTurn(null), 600);
    return () => window.clearTimeout(timer);
  }, [turn]);

  const number = page?.number || 1;
  const busy = loading || !!turn;

  function go(next: number) {
    if (busy || !total || !Number.isInteger(next) || next < 1 || next > total) return;
    if (next === number) {
      setJump(String(number));
      setError('');
      return;
    }
    setLoading(true);
    setError('');
    setRequested(next);
    setAttempt(attempt + 1);
  }

  return (
    <dialog
      ref={dialog}
      className="book-reader"
      aria-labelledby="book-reader-title"
      onCancel={(event) => { event.preventDefault(); onClose(); }}
      onKeyDown={(event) => {
        if (event.target instanceof HTMLInputElement || event.altKey || event.ctrlKey || event.metaKey) return;
        if (event.key === 'ArrowLeft' || event.key === 'ArrowRight') {
          event.preventDefault();
          go(number + (event.key === 'ArrowLeft' ? -1 : 1));
        }
      }}
    >
      <header className="book-reader-heading">
        <span className="book-reader-mark" aria-hidden="true"><BookOpen size={22} strokeWidth={1.75} /></span>
        <div className="book-reader-title">
          <h2 id="book-reader-title">{book.title}</h2>
          <p>{book.publisher}, {book.year}{book.source_url && (
            <> <a href={book.source_url} target="_blank" rel="noreferrer">Sumber resmi <ExternalLink size={12} aria-hidden="true" /></a></>
          )}</p>
        </div>
        <button className="book-reader-icon" type="button" autoFocus aria-label="Tutup buku" onClick={onClose}><X size={22} aria-hidden="true" /></button>
      </header>
      <aside className="book-reader-sidebar" aria-label="Informasi buku">
        <div className="book-reader-jacket">{cover}</div>
        <p className="book-reader-kind">{book.kind === 'buku_siswa' ? 'Buku siswa' : 'Modul Bimtek guru'}</p>
        {total > 0 && (
          <div className="book-reader-position">
            <label htmlFor="book-reader-progress">Posisi baca</label>
            <progress id="book-reader-progress" value={number} max={total} />
          </div>
        )}
        <button type="button" className="book-reader-cover-button" aria-disabled={!page || number === 1 || busy}
          onClick={() => go(1)}><BookOpen size={17} aria-hidden="true" /> Kembali ke sampul</button>
      </aside>
      <div
        ref={stage}
        className="book-reader-stage"
        data-zoomed={zoomed}
        tabIndex={-1}
        aria-busy={loading}
        onTouchStart={(event) => {
          if (!zoomed && event.touches.length === 1) {
            touch.current = { x: event.touches[0].clientX, y: event.touches[0].clientY };
          } else touch.current = null;
        }}
        onTouchCancel={() => { touch.current = null; }}
        onTouchEnd={(event) => {
          const start = touch.current;
          touch.current = null;
          if (!start || !event.changedTouches.length) return;
          const dx = event.changedTouches[0].clientX - start.x;
          const dy = event.changedTouches[0].clientY - start.y;
          if (Math.abs(dx) > 55 && Math.abs(dx) > Math.abs(dy) * 1.5) go(number + (dx < 0 ? 1 : -1));
        }}
      >
        {page && (
          <div className="book-reader-paper" style={{ '--book-page-ratio': page.aspect } as CSSProperties}>
            <img src={page.url} alt={`Halaman PDF ${page.number} dari ${book.label}`} draggable={false} />
            {turn && <div className="book-reader-leaf" data-direction={turn.direction}
              aria-hidden="true" onAnimationEnd={() => setTurn(null)}>
              <img src={turn.page.url} alt="" draggable={false} />
            </div>}
          </div>
        )}
        {loading && <div className="book-reader-notice" role="status">
          <Loader2 size={18} className="motion-safe:animate-spin" aria-hidden="true" />
          Memuat halaman {requested}…
        </div>}
        {error && <div className="book-reader-notice" role="alert">
          {error} <button type="button" onClick={() => { setError(''); setLoading(true); setAttempt(attempt + 1); }}>Coba lagi</button>
        </div>}
      </div>
      <footer className="book-reader-controls">
        <button className="book-reader-icon" type="button" aria-label="Halaman sebelumnya"
          aria-disabled={!page || number <= 1 || busy} onClick={() => go(number - 1)}><ChevronLeft size={25} aria-hidden="true" /></button>
        <form className="book-reader-pagination" onSubmit={(event) => { event.preventDefault(); go(Number(jump)); }}>
          <label htmlFor="book-reader-page">Halaman</label>
          <input id="book-reader-page" type="number" min={1} max={total || 1} inputMode="numeric" required
            value={jump} onChange={(event) => setJump(event.target.value)} disabled={!page} />
          <span aria-live="polite">{total ? `/ ${total}` : ''}</span>
        </form>
        <button className="book-reader-icon book-reader-next" type="button" aria-label="Halaman berikutnya"
          aria-disabled={!page || number >= total || busy} onClick={() => go(number + 1)}><ChevronRight size={25} aria-hidden="true" /></button>
        <button className="book-reader-icon book-reader-zoom" type="button"
          onClick={() => setZoomed(!zoomed)} disabled={!page} aria-label={zoomed ? 'Kecilkan halaman' : 'Perbesar halaman'} aria-pressed={zoomed}>
          {zoomed ? <ZoomOut size={19} aria-hidden="true" /> : <ZoomIn size={19} aria-hidden="true" />}
          <span>{zoomed ? 'Kecilkan' : 'Perbesar'}</span>
        </button>
      </footer>
    </dialog>
  );
}

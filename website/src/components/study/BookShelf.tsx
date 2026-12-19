import { useEffect, useState } from 'react';
import { ArrowRight, BookOpen, Loader2 } from 'lucide-react';
import { naraApi } from '../../api/client';
import type { BookCatalogItem } from '../../types/nara';
import { BookReader } from './BookReader';
import './book-reader.css';

function BookCover({ book }: { book: BookCatalogItem }) {
  const [cover, setCover] = useState<string | null>(null);

  useEffect(() => {
    const controller = new AbortController();
    let url: string | undefined;
    naraApi.getBookPage(book.id, 1, controller.signal, true).then((blob) => {
      if (!controller.signal.aborted) {
        url = URL.createObjectURL(blob);
        setCover(url);
      }
    }).catch(() => {});
    return () => {
      controller.abort();
      if (url) URL.revokeObjectURL(url);
    };
  }, [book.id]);

  return (
    <div className="book-shelf-cover" aria-hidden="true">
      {cover ? <img src={cover} alt="" /> : <BookOpen size={32} strokeWidth={1.6} />}
    </div>
  );
}

export function BookShelf({ level }: { level?: string }) {
  const [books, setBooks] = useState<BookCatalogItem[] | null>(null);
  const [showAll, setShowAll] = useState(false);
  const [selected, setSelected] = useState<BookCatalogItem | null>(null);
  const [error, setError] = useState(false);
  const [attempt, setAttempt] = useState(0);

  useEffect(() => {
    const controller = new AbortController();
    naraApi.getBooks(controller.signal).then(({ books }) => {
      if (!controller.signal.aborted) setBooks(books);
    }).catch(() => {
      if (!controller.signal.aborted) setError(true);
    });
    return () => controller.abort();
  }, [attempt]);

  const recommended = books?.filter((book) => book.levels.includes(level || '')) || [];
  const featured = (recommended.length ? recommended : books || []).slice(0, 3);
  const visibleBooks = showAll ? books || [] : featured;

  return (
    <section className="book-shelf" aria-labelledby="book-shelf-title">
      <header className="book-shelf-heading">
        <div className="book-shelf-title">
          <BookOpen size={21} strokeWidth={1.75} aria-hidden="true" />
          <h2 id="book-shelf-title">Buku rujukan</h2>
        </div>
        {!!books && books.length > featured.length && (
          <button type="button" aria-expanded={showAll} onClick={() => setShowAll(!showAll)}>
            {showAll ? 'Tampilkan pilihan utama' : 'Lihat semua buku'}
            <ArrowRight size={15} aria-hidden="true" />
          </button>
        )}
      </header>
      {error ? (
        <div className="book-shelf-status" role="alert">
          Buku rujukan gagal dimuat.
          <button type="button" onClick={() => { setError(false); setAttempt(attempt + 1); }}>Coba lagi</button>
        </div>
      ) : books === null ? (
        <p className="book-shelf-status" role="status"><Loader2 size={16} className="motion-safe:animate-spin" /> Memuat buku…</p>
      ) : books.length === 0 ? (
        <p className="book-shelf-status">Berkas buku belum tersedia.</p>
      ) : (
        <div className="book-shelf-list">
          {visibleBooks.map((book) => (
            <button key={book.id} type="button" className="book-shelf-card" onClick={() => setSelected(book)}>
              <BookCover book={book} />
              <span className="book-shelf-copy">
                <span className="book-shelf-type">{book.kind === 'buku_siswa' ? 'Buku siswa' : 'Modul Bimtek guru'}</span>
                <strong>{book.kind === 'buku_siswa' ? book.title.split(' untuk ').at(-1) : book.title.split(' (Bimtek')[0]}</strong>
                <span className="book-shelf-link">Buka buku <ArrowRight size={15} aria-hidden="true" /></span>
              </span>
            </button>
          ))}
        </div>
      )}
      {selected && <BookReader key={selected.id} book={selected} cover={<BookCover book={selected} />} onClose={() => setSelected(null)} />}
    </section>
  );
}

"""Student-facing adaptations of specific pages in the supplied materi/ PDFs."""

from dataclasses import dataclass


@dataclass(frozen=True, slots=True)
class Book:
    file: str
    title: str
    label: str
    kind: str
    isbn: str | None = None
    url: str | None = None

    @property
    def publisher(self) -> str:
        if self.kind == "buku_siswa":
            return "Pusat Perbukuan, Kemendikdasmen"
        return "Direktorat Jenderal Guru, Tenaga Kependidikan dan Pendidikan Guru, Kemendikdasmen"


def student_book(file: str, grade: str, tag: str, isbn: str, slug: str) -> Book:
    return Book(file, f"Koding dan Kecerdasan Artifisial untuk {grade}", f"Buku {tag}",
                "buku_siswa", isbn, f"https://buku.kemendikdasmen.go.id/katalog/{slug}")


def teacher_module(file: str, level: str, number: int, title: str) -> Book:
    return Book(file, f"Modul {number}: {title} (Bimtek Guru Jenjang {level})",
                f"Modul Guru {level} {number}", "modul_bimtek_guru")


SD5 = student_book("KELAS 5 SD.pdf", "SD/MI Kelas V", "SD/MI V", "978-634-00-2037-3",
                   "koding-dan-kecerdasan-artifisial-untuk-sdmi-kelas-v")
SMA10 = student_book("KELAS 10 SMA.pdf", "SMA/MA Kelas X", "SMA/MA X", "978-634-00-2054-0",
                     "koding-dan-kecerdasan-artifisial-untuk-smama-kelas-x")
SMA11 = student_book("KELAS 11 SMA.pdf", "SMA/MA Kelas XI", "SMA/MA XI", "978-634-00-2055-7",
                     "koding-dan-kecerdasan-artifisial-untuk-smama-kelas-xi")
SD3_MODULE = teacher_module("KELAS 3 SD.pdf", "SD", 3, "Konsep Dasar Kecerdasan Artifisial (Fase C)")
SD4_MODULE = teacher_module("KELAS 4 SD.pdf", "SD", 4, "Pemanfaatan Kecerdasan Artifisial (Fase C)")
SMP1 = teacher_module("SMP KELAS 7.pdf", "SMP", 1, "Mata Pelajaran Koding dan Kecerdasan Artifisial pada Kurikulum Nasional")
SMP2 = teacher_module("SMP KELAS 8.pdf", "SMP", 2, "Literasi Algoritma dan Konten Digital")
SMP3 = teacher_module("SMP KELAS 9.pdf", "SMP", 3, "Etika dan Resiko Kecerdasan Artifisial")
SMK1 = teacher_module("KELAS 10 SMA-SMK.pdf", "SMA/SMK", 1, "Mata Pelajaran Koding dan Kecerdasan Artifisial pada Kurikulum Nasional")
SMK2 = teacher_module("KELAS 11 SMA-SMK.pdf", "SMA/SMK", 2, "Pengoperasian, Pengaplikasian, dan Kolaborasi Perangkat Kecerdasan Artifisial")
SMK3 = teacher_module("KELAS 3 SMA-SMK.pdf", "SMA/SMK", 3, "Rekayasa Prompt Untuk Kreasi Konten")


@dataclass(frozen=True, slots=True)
class Lesson:
    id: int
    title: str
    book: Book
    pdf_start: int
    pdf_end: int
    paragraphs: tuple[str, ...]

    def payload(self, *, include_content: bool = True) -> dict:
        pages = f"{self.pdf_start}-{self.pdf_end}" if self.pdf_start != self.pdf_end else str(self.pdf_start)
        data = {
            "id": self.id,
            "title": self.title,
            "subject": "informatika",
            "source_label": f"{self.book.label} | Kemendikdasmen 2025 | PDF {pages}",
            "source": {
                "title": self.book.title,
                "type": self.book.kind,
                "publisher": self.book.publisher,
                "year": 2025,
                "file": self.book.file,
                "pdf_page_start": self.pdf_start,
                "pdf_page_end": self.pdf_end,
                "isbn": self.book.isbn,
                "url": self.book.url,
                "adaptation": "Ringkasan NARA berdasarkan halaman PDF yang dirujuk",
            },
        }
        if include_content:
            data["content"] = "\n\n".join(self.paragraphs)
        return data


# The page ranges use the physical PDF index, starting at 1. The prose and exercises
# are written for NARA from the cited sections, not exported textbook chapters.
_LESSONS = {
    "SD-5": (
        Lesson(501, "Mencari penyebab masalah", SD5, 17, 24, (
            "Sebelum memperbaiki sesuatu, cari tahu apa yang membuatnya bermasalah. Periksa satu bagian pada satu waktu supaya penyebabnya lebih mudah ditemukan.",
            "Coba dengan mainan yang tidak berjalan. Periksa roda dan baterainya satu per satu. Setelah diperbaiki, uji lagi dan lihat apakah masalahnya selesai.",
        )),
        Lesson(502, "Data untuk belajar mengenali", SD5, 107, 111, (
            "Sistem kecerdasan artifisial belajar mengenali sesuatu dari contoh. Jika contohnya hanya kucing putih, sistem bisa bingung saat melihat kucing dengan warna lain.",
            "Coba gambar tiga kucing yang berbeda. Cari ciri yang tetap sama. Contoh yang beragam membantu sistem mengenali lebih banyak kemungkinan.",
        )),
        Lesson(503, "Mengelompokkan benda", SD5, 150, 155, (
            "Klasifikasi berarti menaruh benda ke kelompok sesuai aturan. Di perpustakaan, buku bisa disusun menurut jenisnya agar lebih mudah dicari.",
            "Ambil beberapa benda dari meja. Kelompokkan menurut warna, lalu kelompokkan lagi menurut kegunaan. Perhatikan benda yang berpindah kelompok karena aturannya berubah.",
        )),
    ),
    "SD-6": (
        Lesson(601, "Mesin cerdas dan mesin biasa", SD3_MODULE, 15, 16, (
            "Mesin biasa menjalankan aturan yang dipasang pembuatnya. Sebagian mesin cerdas dapat memperbaiki hasilnya setelah belajar dari data.",
            "Bandingkan kipas bertombol dengan aplikasi yang mengenali gambar. Kipas mengikuti pilihan tombol. Aplikasi menebak isi gambar dari pola yang sudah dipelajarinya.",
        )),
        Lesson(602, "Memeriksa jawaban KA", SD4_MODULE, 22, 23, (
            "Jawaban kecerdasan artifisial bisa terlihat meyakinkan meski salah. Bandingkan fakta penting dengan buku, situs resmi, atau penjelasan guru sebelum memakainya.",
            "Pilih satu fakta dari jawaban KA. Temukan sumber untuk memeriksanya. Jika hasilnya berbeda, catat bagian mana yang perlu diperbaiki.",
        )),
    ),
    "SMP": (
        Lesson(701, "Empat langkah berpikir komputasional", SMP1, 21, 23, (
            "Pecah masalah menjadi bagian kecil. Cari bagian yang punya pola serupa, lalu pilih informasi yang paling penting. Gunakan hasilnya untuk menyusun langkah penyelesaian.",
            "Coba susun jadwal piket. Daftar tugas dan hari, cari tugas yang berulang, buang informasi yang tidak diperlukan, lalu buat aturan pembagiannya.",
        )),
        Lesson(702, "Membersihkan dan mengelompokkan data", SMP2, 9, 12, (
            "Data perlu diperiksa sebelum dipakai mencari pola. Entri ganda atau penulisan kategori yang berbeda bisa membuat hasil pengelompokan keliru.",
            "Buat tabel minuman favorit kelas. Samakan penulisan nama, periksa entri yang ganda, lalu hitung pilihan per kategori dan bandingkan hasilnya.",
        )),
        Lesson(703, "Mengenali konten manipulatif", SMP3, 22, 25, (
            "Deepfake memakai kecerdasan artifisial untuk membuat gambar, suara, atau video yang seolah-olah asli. Kejanggalan pada wajah atau suara bisa jadi petunjuk awal.",
            "Sebelum membagikan video yang meragukan, periksa pengunggah, cari versi aslinya, dan bandingkan dengan sumber tepercaya. Kemiripan visual saja belum cukup.",
        )),
    ),
    "SMA-10": (
        Lesson(1001, "Berpikir komputasional", SMA10, 18, 23, (
            "Pecah masalah yang rumit menjadi bagian yang bisa dikerjakan. Cari pola, pilih informasi penting, lalu tulis langkah penyelesaian secara berurutan.",
            "Ambil satu tugas kelompok. Catat siapa yang mengerjakan setiap bagian dan kapan hasilnya dibutuhkan. Uji apakah urutannya masuk akal jika satu anggota berhalangan.",
        )),
        Lesson(1002, "Algoritma dan diagram alir", SMA10, 45, 50, (
            "Algoritma memberi urutan instruksi yang jelas. Diagram alir membantu melihat arah proses dan cabang keputusan sebelum algoritma ditulis sebagai program.",
            "Buat diagram alir untuk memeriksa PIN. Mulai dengan membaca masukan, buat keputusan PIN cocok atau tidak, lalu tentukan hasil dari kedua cabang itu.",
        )),
        Lesson(1003, "Mengenali pola citra dan suara", SMA10, 122, 125, (
            "Citra dan suara punya ciri yang dapat diperbandingkan. Pada gambar, amati bentuk atau warna. Pada suara, amati perbedaan tinggi nada atau durasi.",
            "Kelompokkan beberapa gambar dan rekaman pendek menurut ciri yang kamu pilih. Jelaskan aturan yang kamu pakai dan contoh yang sulit dikelompokkan.",
        )),
    ),
    "SMA-11": (
        Lesson(1101, "Kolaborasi manusia dan KA", SMA11, 16, 20, (
            "Kecerdasan artifisial bisa mempercepat pekerjaan teknis saat membuat konten. Manusia tetap menentukan tujuan, memilih hasil, dan memeriksa kualitas sebelum menerbitkan.",
            "Buat ide poster dengan dan tanpa bantuan KA. Bandingkan bagian yang terbantu dan bagian yang tetap membutuhkan keputusan kreatifmu.",
        )),
        Lesson(1102, "Otomatisasi di dunia kerja", SMA11, 45, 47, (
            "KA dapat mengambil alih sebagian pekerjaan rutin. Waktu yang tersisa bisa dipakai untuk tugas yang memerlukan penilaian, komunikasi, atau pemecahan masalah.",
            "Pilih satu pekerjaan yang kamu kenal. Bedakan tugas yang bisa dibantu otomatisasi dengan tugas yang tetap membutuhkan tanggung jawab manusia.",
        )),
        Lesson(1103, "Encoding untuk mengolah data", SMA11, 142, 146, (
            "Data mentah dapat memiliki berbagai jenis dan format. Encoding mengubah representasinya agar bisa diproses komputer dengan aturan yang konsisten.",
            "Coba buat tabel kehadiran. Tentukan cara mengodekan hadir dan absen, lalu periksa apakah orang lain bisa membaca kembali artinya dari aturan itu.",
        )),
    ),
    "SMA-12": (
        Lesson(1201, "Merancang prompt yang jelas", SMK3, 14, 16, (
            "Prompt membantu menjelaskan tugas kepada KA generatif. Berikan tujuan, konteks, bentuk keluaran, dan batasan yang penting untuk hasil yang kamu perlukan.",
            "Coba minta ide poster dua kali. Pada percobaan kedua, tambahkan siapa pembacanya, jumlah ide yang diminta, dan unsur yang wajib ada. Bandingkan hasilnya.",
        )),
        Lesson(1202, "Memeriksa dan memperbaiki keluaran", SMK3, 30, 32, (
            "Periksa apakah keluaran KA sesuai instruksi dan apakah klaimnya masuk akal. Bandingkan angka dan fakta penting dengan sumber lain sebelum dipakai.",
            "Kalau hasilnya kurang tepat, ubah satu bagian prompt dan bandingkan jawabannya. Catat apakah revisi memperbaiki persoalan yang kamu temukan.",
        )),
    ),
    "SMK-10": (
        Lesson(10101, "Dari rancangan ke program", SMK1, 17, 18, (
            "Koding mengubah rancangan menjadi instruksi yang bisa dijalankan komputer. Pemrograman juga mencakup merancang solusi, menguji hasil, dan memperbaiki kesalahan.",
            "Rancang pencatatan barang masuk. Tuliskan masukan dan hasil yang kamu perlukan, lalu tentukan satu kasus uji, misalnya ketika kolom jumlah kosong.",
        )),
        Lesson(10102, "Memecah masalah bengkel", SMK1, 25, 26, (
            "Dekomposisi membantu memecah masalah besar. Pengenalan pola menemukan kesamaan, abstraksi memilih rincian yang penting, dan algoritma menyusun urutan tindakan.",
            "Terapkan empat langkah itu untuk mencatat peminjaman alat. Coba jelaskan bagaimana prosedurnya menangani alat yang sudah dipinjam.",
        )),
    ),
    "SMK-11": (
        Lesson(11101, "Dari data ke prediksi", SMK2, 21, 23, (
            "Data seperti gambar, angka, atau suara dipakai untuk melatih model. Saat diberi masukan baru, model menggunakan pola yang dipelajari untuk membuat keluaran.",
            "Rancang contoh sistem pengelompokan barang. Daftar data yang perlu dikumpulkan dan kemungkinan salah prediksi yang perlu diuji sebelum sistem dipakai.",
        )),
        Lesson(11102, "KA sebagai alat kolaborasi", SMK2, 56, 58, (
            "Dalam desain dan analisis data, KA dapat membantu membuat variasi atau mencari pola. Hasilnya perlu ditinjau manusia dengan mempertimbangkan tujuan pekerjaan.",
            "Pilih satu tugas produksi konten atau analisis. Catat bagian yang bisa dibantu KA dan bagian yang perlu diverifikasi oleh tim.",
        )),
    ),
}
_DEFAULT_LEVELS = {"SD": "SD-5", "SMA": "SMA-10", "SMK": "SMK-10"}
_BY_ID = {lesson.id: lesson for lessons in _LESSONS.values() for lesson in lessons}


def textbook_lessons(level: str) -> tuple[Lesson, ...]:
    level = level.strip().upper()
    if level in {"SMP-7", "SMP-8", "SMP-9"}:
        level = "SMP"
    if level == "SMK-12":
        level = "SMA-12"  # The source is a joint SMA/SMK teacher module.
    return _LESSONS.get(_DEFAULT_LEVELS.get(level, level), ())


def textbook_lesson(material_id: int) -> Lesson | None:
    return _BY_ID.get(material_id)

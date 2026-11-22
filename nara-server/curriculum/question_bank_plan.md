# Rencana Bank Soal KKA NARA

## Target Per Kelas

| Jenjang | Kelas | Target awal | Komposisi utama |
|---|---:|---:|---|
| SD | 4 | 24 | konsep, urutan, keamanan |
| SD | 5 | 30 | koding visual, algoritma |
| SD | 6 | 30 | pengantar KA, etika |
| SMP | 7 | 36 | algoritma, Python dasar |
| SMP | 8 | 36 | data, konten digital |
| SMP | 9 | 36 | ML dasar, KA generatif |
| SMA | 10 | 48 | Python, algoritma, ML dasar |
| SMA | 11 | 48 | OOP, data, kolaborasi KA |
| SMA | 12 | 60 | ML, NLP, evaluasi model |
| SMK | 10 | 48 | literasi KA sesuai jurusan |
| SMK | 11 | 60 | otomasi, API, data, prompt |
| SMK | 12 | 72 | proyek profesional dan portofolio |

Target awal: **528 soal**. Bank soal dapat ditambah setelah analitik jawaban
menunjukkan topik yang masih sulit.

## Komposisi Soal per Kelas

- 35% pilihan ganda konsep.
- 15% benar/salah untuk miskonsepsi umum.
- 20% membaca output atau potongan kode.
- 15% short answer atau perhitungan sederhana.
- 15% studi kasus, etika, dan pengambilan keputusan.

Untuk SMK, minimal 60% soal pada kelas 10-12 harus menyebut konteks konsentrasi
keahlian atau masalah kerja yang familier bagi siswa.

## Metadata Wajib

Setiap soal harus memiliki `education_level`, `grade`, `track` jika SMK,
`topic`, `difficulty`, `question_type`, `correct_answer`, `explanation`, dan
`source_refs`. `material_id` tetap digunakan oleh server untuk relasi materi.

## Aturan Kualitas

- Satu soal menguji satu kompetensi utama.
- Distraktor harus masuk akal dan tidak ambigu.
- Penjelasan menerangkan alasan jawaban benar.
- Soal tidak boleh bergantung pada versi aplikasi tertentu.
- Soal etika memakai kasus nyata yang aman untuk usia siswa.
- Jawaban short answer perlu memiliki daftar kata kunci atau normalisasi.
- Soal yang memakai data, kode, atau definisi harus memiliki sumber rujukan.

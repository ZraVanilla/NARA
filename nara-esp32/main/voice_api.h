#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Kirim audio WAV (16 kHz mono 16-bit) ke endpoint voice NARA, dapatkan
 * jawaban AI (teks) dan respons PCM WAV (16 kHz mono 16-bit) untuk diputar.
 *
 * Memori hasil di-alokasikan via heap; caller wajib free().
 *
 * @param wav        buffer WAV lengkap (dengan header)
 * @param wav_len    panjang wav dalam byte
 * @param out_reply  (out) teks jawaban AI (malloc; free setelah dipakai)
 * @param out_pcm    (out) buffer PCM raw 16-bit hasil malloc (free setelah dipakai); bisa NULL
 * @param out_pcm_len (out) panjang pcm dalam byte
 * @return true bila request sukses (HTTP 200)
 */
bool voice_api_ask(const uint8_t *wav, size_t wav_len,
                   char **out_reply, int16_t **out_pcm, size_t *out_pcm_len);

/* Mainkan buffer PCM mentah (16 kHz mono 16-bit) via MAX98357. */
void voice_api_play_pcm(const int16_t *pcm, size_t pcm_len);

/* Teman belajar: kirim teks ke server, dapatkan audio, lalu mainkan.
 * blocking sampai selesai playback. */
bool voice_api_speak(const char *text);

/* Rekam `seconds` detik audio dari INMP441 sebagai WAV 16 kHz mono 16-bit.
 * Buffer hasil di-alokasikan via heap.
 *
 * @param seconds   durasi rekam (1..10)
 * @param out_wav   (out) buffer WAV (malloc; free setelah dipakai)
 * @param out_wav_len (out) panjang wav dalam byte
 * @return true bila sukses
 */
bool voice_api_record(int seconds, uint8_t **out_wav, size_t *out_wav_len);
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Siapkan lock playback bersama sebelum task voice/MQTT dijalankan. */
bool voice_api_init(void);

/* Hentikan perekaman suara secara manual (misal saat tombol pemicu ditekan kembali). */
void voice_api_stop_record(void);

/* Kirim audio WAV (16 kHz mono 16-bit) ke endpoint voice NARA, dapatkan
 * jawaban AI (teks) dan respons PCM WAV (16 kHz mono 16-bit) untuk diputar.
 *
 * Memori hasil di-alokasikan via heap; caller wajib free().
 *
 * @param wav        buffer WAV lengkap (dengan header)
 * @param wav_len    panjang wav dalam byte
 * @param out_text   (out) transkrip suara pengguna (malloc; free setelah dipakai)
 * @param out_reply  (out) teks jawaban AI (malloc; free setelah dipakai)
 * @param out_pcm    (out) buffer PCM raw 16-bit hasil malloc (free setelah dipakai); bisa NULL
 * @param out_pcm_len (out) panjang pcm dalam byte
 * @return true bila request sukses (HTTP 200)
 */
bool voice_api_ask(const uint8_t *wav, size_t wav_len,
                   char **out_text, char **out_reply,
                   int16_t **out_pcm, size_t *out_pcm_len);

/* Kirim audio WAV + foto JPEG (base64) ke endpoint vision NARA, dapatkan
 * jawaban AI (teks) dan respons PCM WAV untuk diputar.
 *
 * Memori hasil di-alokasikan via heap; caller wajib free().
 *
 * @param image_b64  string base64 JPEG (boleh NULL -> fallback ke ask biasa)
 * @param out_text   (out) transkrip suara pengguna (malloc; free setelah dipakai)
 * @param out_reply  (out) teks jawaban AI (malloc; free setelah dipakai)
 * @param out_pcm    (out) buffer PCM raw 16-bit hasil malloc (free setelah dipakai); bisa NULL
 * @param out_pcm_len (out) panjang pcm dalam byte
 * @return true bila request sukses (HTTP 200)
 */
bool voice_api_ask_vision(const uint8_t *wav, size_t wav_len, const char *image_b64,
                          char **out_text, char **out_reply,
                          int16_t **out_pcm, size_t *out_pcm_len);
bool voice_api_ask_vision_mode(const uint8_t *wav, size_t wav_len, const char *image_b64,
                               const char *vision_mode,
                               char **out_text, char **out_reply,
                               int16_t **out_pcm, size_t *out_pcm_len);

/* Atur volume speaker (0..100%) dan mainkan nada tes singkat via MAX98357. */
void voice_api_set_volume(int percent);
int voice_api_get_volume(void);
void voice_api_play_beep(void);
void voice_api_play_chime(bool listen_start);
bool voice_api_last_had_speech(void);

/* Mainkan buffer PCM mentah (16 kHz mono 16-bit) via MAX98357. */
void voice_api_play_pcm(const int16_t *pcm, size_t pcm_len);

/* Teman belajar: kirim teks ke server, dapatkan audio, lalu mainkan.
 * blocking sampai selesai playback. */
bool voice_api_speak(const char *text);

/* HTTP + WAV/PCM: download WAV dari URL lalu stream ke I2S DMA (MAX98357),
 * tanpa decoder. blocking sampai selesai playback. */
bool voice_api_speak_url(const char *url);

/* Rekam audio dari INMP441 dengan Voice Activity Detection (VAD) pintar.
 * Perekaman otomatis berhenti ketika pengguna selesai bicara (keheningan ~750ms),
 * atau saat ditekan stop manual, hingga batas `seconds` detik.
 *
 * @param seconds   durasi maksimum rekam (1..10, default 7)
 * @param out_wav   (out) buffer WAV (free setelah dipakai)
 * @param out_wav_len (out) panjang wav dalam byte
 * @return true bila sukses
 */
bool voice_api_record(int seconds, uint8_t **out_wav, size_t *out_wav_len);

#ifdef __cplusplus
}
#endif

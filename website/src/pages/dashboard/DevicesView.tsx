import { useEffect, useState } from 'react';
import {
  BookOpen,
  CheckCircle2,
  Code2,
  Cpu,
  DownloadCloud,
  Link2,
  Loader2,
  Mic,
  RefreshCw,
  Send,
  Volume2,
  Wifi,
  WifiOff,
  Zap,
} from 'lucide-react';
import { ApiError, naraApi } from '../../api/client';
import { OneTimeCode } from '../../components/bencho/OneTimeCode';
import type { Device, FirmwareInfo } from '../../types/nara';

interface DevicesViewProps {
  devices: Device[];
  onRefresh: () => Promise<void>;
}

const MODES = [
  { id: 'learning', label: 'Belajar', icon: BookOpen, color: 'bg-blue-600 hover:bg-blue-700' },
  { id: 'practice', label: 'Latihan', icon: Zap, color: 'bg-emerald-600 hover:bg-emerald-700' },
  { id: 'voice_with_ai', label: 'Voice AI', icon: Mic, color: 'bg-rose-600 hover:bg-rose-700' },
  { id: 'coding_lab', label: 'Coding Lab', icon: Code2, color: 'bg-amber-600 hover:bg-amber-700' },
];

export function DevicesView({ devices, onRefresh }: DevicesViewProps) {
  const [refreshing, setRefreshing] = useState(false);
  const [sendingKey, setSendingKey] = useState<string | null>(null);
  const [speakText, setSpeakText] = useState('');
  const [firmware, setFirmware] = useState<FirmwareInfo | null>(null);
  const [feedback, setFeedback] = useState<{ type: 'ok' | 'err'; text: string } | null>(null);

  useEffect(() => {
    naraApi.getLatestFirmware().then(setFirmware).catch(() => {});
  }, []);

  async function handleOtaUpdate(deviceId: string) {
    setSendingKey(`${deviceId}:ota`);
    setFeedback(null);
    try {
      await naraApi.triggerDeviceOta(deviceId);
      setFeedback({
        type: 'ok',
        text: `Perintah OTA Firmware v${firmware?.version || 'terbaru'} terkirim ke konsol ${deviceId} via MQTT.`,
      });
    } catch (err) {
      setFeedback({
        type: 'err',
        text: err instanceof ApiError ? err.detail : 'Gagal mengirim perintah OTA update.',
      });
    } finally {
      setSendingKey(null);
    }
  }

  async function handleVerifyCode(digits: string): Promise<boolean> {
    setFeedback(null);
    try {
      await naraApi.linkDeviceByCode(digits);
      setFeedback({
        type: 'ok',
        text: 'Konsol NARA berhasil dihubungkan ke akun kamu! Layar konsol akan otomatis masuk ke Home.',
      });
      await onRefresh();
      return true;
    } catch (err) {
      setFeedback({
        type: 'err',
        text: err instanceof ApiError ? err.detail : 'Kode pairing tidak valid atau sudah kedaluwarsa.',
      });
      return false;
    }
  }

  async function handleRefresh() {
    setRefreshing(true);
    try {
      await onRefresh();
    } finally {
      setRefreshing(false);
    }
  }

  async function handleSetMode(deviceId: string, mode: string) {
    setSendingKey(`${deviceId}:${mode}`);
    setFeedback(null);
    try {
      await naraApi.sendDeviceCommand(deviceId, 'set_mode', { mode });
      setFeedback({
        type: 'ok',
        text: `Perintah ganti mode ke "${mode}" terkirim ke konsol ${deviceId}.`,
      });
      await onRefresh();
    } catch (err) {
      setFeedback({
        type: 'err',
        text: err instanceof ApiError ? err.detail : 'Gagal mengirim perintah ke konsol.',
      });
    } finally {
      setSendingKey(null);
    }
  }

  async function handleSpeak(deviceId: string) {
    if (!speakText.trim()) return;
    setSendingKey(`${deviceId}:speak`);
    setFeedback(null);
    try {
      await naraApi.sendDeviceCommand(deviceId, 'speak', { text: speakText.trim() });
      setSpeakText('');
      setFeedback({ type: 'ok', text: `Pesan suara dikirim ke speaker konsol ${deviceId}.` });
    } catch (err) {
      setFeedback({
        type: 'err',
        text: err instanceof ApiError ? err.detail : 'Gagal mengirim pesan suara.',
      });
    } finally {
      setSendingKey(null);
    }
  }

  return (
    <div className="space-y-6">
      <div className="flex flex-col justify-between gap-3 sm:flex-row sm:items-center">
        <div>
          <h1 className="text-2xl font-extrabold text-white">Device Hub — Konsol NARA</h1>
          <p className="text-sm text-slate-400">
            Hubungkan konsol fisik ESP32-S3 pakai kode 6-digit dan kontrol mode secara realtime.
          </p>
        </div>
        <button
          type="button"
          onClick={handleRefresh}
          disabled={refreshing}
          className="inline-flex w-fit items-center gap-2 rounded-xl border border-white/[0.09] bg-[#112866] px-4 py-2 text-xs font-bold text-slate-200 shadow-sm transition hover:bg-white/[0.06]"
        >
          <RefreshCw className={`h-3.5 w-3.5 ${refreshing ? 'animate-spin' : ''}`} />
          Muat Ulang Status
        </button>
      </div>

      {feedback && (
        <div
          className={`flex items-start gap-2 rounded-2xl border px-4 py-3 text-sm font-medium ${
            feedback.type === 'ok'
              ? 'border-emerald-400/25 bg-emerald-500/10 text-emerald-300'
              : 'border-rose-400/25 bg-rose-500/10 text-rose-300'
          }`}
        >
          <CheckCircle2 className="mt-0.5 h-4 w-4 shrink-0" />
          <span>{feedback.text}</span>
        </div>
      )}

      {/* 6-Digit Pairing Card */}
      <div className="rounded-3xl border border-blue-400/25 bg-gradient-to-br from-blue-50/80 via-white to-sky-50/60 p-6 shadow-sm">
        <div className="flex flex-col gap-5 lg:flex-row lg:items-center lg:justify-between">
          <div className="max-w-lg">
            <div className="mb-2 inline-flex items-center gap-1.5 rounded-full bg-blue-500/15 px-3 py-1 text-xs font-bold text-blue-300">
              <Link2 className="h-3.5 w-3.5" />
              Pairing Kode 6-Digit
            </div>
            <h2 className="text-lg font-extrabold text-white">
              Hubungkan Konsol Fisik NARA Baru
            </h2>
            <p className="mt-1 text-xs leading-relaxed text-slate-300">
              Nyalakan konsol NARA dan sambungkan ke Wi-Fi. Saat layar 4.0&quot; ILI9488 menampilkan
              kode aktivasi <strong>6 digit</strong>, ketikkan angkanya di sini.
            </p>
          </div>

          <div className="flex flex-col items-center gap-2">
            <OneTimeCode
              length={6}
              corner={12}
              verifiedLabel="Terhubung"
              onVerify={handleVerifyCode}
            />
            <span className="text-[11px] font-medium text-slate-400">
              Ketik atau tempel 6 digit angka — otomatis terverifikasi
            </span>
          </div>
        </div>
      </div>

      {/* Connected Devices List */}
      {devices.length === 0 ? (
        <div className="rounded-3xl border border-dashed border-white/[0.14] bg-[#112866] p-10 text-center">
          <div className="mx-auto mb-3 flex h-12 w-12 items-center justify-center rounded-2xl bg-white/[0.06] text-slate-400">
            <Cpu className="h-6 w-6" />
          </div>
          <h3 className="text-base font-extrabold text-white">Belum Ada Konsol Terhubung</h3>
          <p className="mx-auto mt-1 max-w-md text-xs text-slate-400">
            Masukkan kode 6-digit dari layar konsol NARA di kolom atas untuk mulai menyinkronkan
            materi dan mengontrol mode konsol dari web.
          </p>
        </div>
      ) : (
        <div className="grid gap-5">
          {devices.map((dev) => {
            const isOnline = dev.status?.toLowerCase() === 'online';
            return (
              <div
                key={dev.id}
                className="rounded-3xl border border-white/[0.09] bg-[#112866] p-6 shadow-sm"
              >
                <div className="flex flex-wrap items-start justify-between gap-4 border-b border-white/[0.06] pb-5">
                  <div className="flex items-center gap-3.5">
                    <div
                      className={`flex h-12 w-12 items-center justify-center rounded-2xl ${
                        isOnline ? 'bg-emerald-500/10 text-emerald-600' : 'bg-white/[0.06] text-slate-400'
                      }`}
                    >
                      {isOnline ? <Wifi className="h-6 w-6" /> : <WifiOff className="h-6 w-6" />}
                    </div>
                    <div>
                      <div className="flex items-center gap-2">
                        <h3 className="text-lg font-extrabold text-white">{dev.name}</h3>
                        <span
                          className={`rounded-full px-2.5 py-0.5 text-[11px] font-bold uppercase ${
                            isOnline
                              ? 'bg-emerald-500/15 text-emerald-300'
                              : 'bg-white/[0.06] text-slate-400'
                          }`}
                        >
                          {isOnline ? 'Online' : 'Offline'}
                        </span>
                      </div>
                      <p className="mt-0.5 font-mono text-xs text-slate-400">
                        ID: {dev.device_id} • Mode aktif:{' '}
                        <strong className="text-blue-400">{dev.mode}</strong>
                        {dev.firmware_version ? ` • FW v${dev.firmware_version}` : ''}
                      </p>
                    </div>
                  </div>
                  <button
                    type="button"
                    disabled={sendingKey === `${dev.device_id}:ota`}
                    onClick={() => handleOtaUpdate(dev.device_id)}
                    className="inline-flex items-center gap-1.5 rounded-xl border border-white/[0.09] bg-[#08163D] px-3.5 py-2 text-xs font-bold text-slate-200 transition hover:border-blue-400/40 hover:bg-blue-500/15 hover:text-blue-700 disabled:opacity-50"
                    title={firmware?.changelog || 'Kirim perintah update firmware Over-The-Air'}
                  >
                    {sendingKey === `${dev.device_id}:ota` ? (
                      <Loader2 className="h-3.5 w-3.5 animate-spin" />
                    ) : (
                      <DownloadCloud className="h-3.5 w-3.5" />
                    )}
                    OTA Update {firmware ? `(v${firmware.version})` : ''}
                  </button>
                </div>

                {/* Remote Mode Switcher */}
                <div className="mt-5">
                  <p className="mb-2.5 text-xs font-bold text-slate-300">
                    Ganti Mode Konsol Jarak Jauh (MQTT):
                  </p>
                  <div className="grid grid-cols-2 gap-2.5 sm:grid-cols-4">
                    {MODES.map((m) => {
                      const Icon = m.icon;
                      const isCurrent = dev.mode?.toLowerCase() === m.id;
                      const busy = sendingKey === `${dev.device_id}:${m.id}`;
                      return (
                        <button
                          key={m.id}
                          type="button"
                          disabled={busy}
                          onClick={() => handleSetMode(dev.device_id, m.id)}
                          className={`flex items-center justify-center gap-2 rounded-xl px-3.5 py-2.5 text-xs font-bold text-white shadow-sm transition ${
                            m.color
                          } ${isCurrent ? 'ring-2 ring-slate-900 ring-offset-2' : 'opacity-90 hover:opacity-100'}`}
                        >
                          {busy ? (
                            <Loader2 className="h-3.5 w-3.5 animate-spin" />
                          ) : (
                            <Icon className="h-3.5 w-3.5" />
                          )}
                          {m.label}
                        </button>
                      );
                    })}
                  </div>
                </div>

                {/* Remote TTS Speak */}
                <div className="mt-5 flex flex-col gap-2 border-t border-white/[0.06] pt-4 sm:flex-row">
                  <div className="relative flex-1">
                    <Volume2 className="pointer-events-none absolute top-1/2 left-3 h-4 w-4 -translate-y-1/2 text-slate-400" />
                    <input
                      type="text"
                      value={speakText}
                      onChange={(e) => setSpeakText(e.target.value)}
                      placeholder="Kirim teks suara (TTS) ke speaker konsol..."
                      className="w-full rounded-xl border border-white/[0.09] py-2.5 pr-3 pl-9 text-xs outline-none focus:border-blue-500"
                    />
                  </div>
                  <button
                    type="button"
                    disabled={!speakText.trim() || sendingKey === `${dev.device_id}:speak`}
                    onClick={() => handleSpeak(dev.device_id)}
                    className="inline-flex items-center justify-center gap-1.5 rounded-xl bg-slate-900 px-4 py-2.5 text-xs font-bold text-white transition hover:bg-slate-800 disabled:opacity-50"
                  >
                    <Send className="h-3.5 w-3.5" />
                    Ucapkan di Konsol
                  </button>
                </div>
              </div>
            );
          })}
        </div>
      )}
    </div>
  );
}

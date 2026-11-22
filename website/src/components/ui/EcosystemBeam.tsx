import { motion } from 'motion/react';
import { Cpu, Globe, Radio, Server, Sparkles, Wifi } from 'lucide-react';

export function EcosystemBeam() {
  return (
    <div className="relative overflow-hidden rounded-3xl border border-white/10 bg-slate-900/60 p-6 backdrop-blur-md sm:p-10">
      <div className="pointer-events-none absolute inset-0 nara-dot-grid opacity-35" />

      <div className="relative z-10 grid items-center gap-8 md:grid-cols-3">
        {/* Node 1: Konsol Fisik */}
        <motion.div
          initial={{ opacity: 0, x: -20 }}
          whileInView={{ opacity: 1, x: 0 }}
          viewport={{ once: true }}
          className="relative rounded-2xl border border-sky-400/30 bg-slate-950/90 p-5 shadow-[0_0_40px_rgba(56,189,248,0.12)]"
        >
          <div className="mb-3 flex items-center justify-between">
            <div className="flex h-11 w-11 items-center justify-center rounded-xl bg-sky-500/20 text-sky-400">
              <Cpu className="h-5 w-5" />
            </div>
            <span className="inline-flex items-center gap-1.5 rounded-full bg-emerald-500/15 px-2.5 py-0.5 font-mono text-[10px] font-bold text-emerald-300">
              <Wifi className="h-3 w-3" />
              ONLINE
            </span>
          </div>
          <h3 className="text-base font-extrabold text-white">Konsol ESP32-S3</h3>
          <p className="mt-1 text-xs leading-relaxed text-slate-400">
            Layar 4.0&quot; ILI9488 menampilkan kode 6-digit, materi, kuis, &amp; mikrofon AI.
          </p>
          <div className="mt-3 flex items-center gap-2 font-mono text-[10px] text-sky-300">
            <span className="rounded bg-white/5 px-2 py-0.5">PAIR: 482 910</span>
            <span className="rounded bg-white/5 px-2 py-0.5">480×320</span>
          </div>
        </motion.div>

        {/* Node 2: Server FastAPI + MQTT + AI (Center Hub with animated beam connectors) */}
        <div className="relative flex flex-col items-center">
          {/* Desktop horizontal animated beams */}
          <div className="pointer-events-none absolute top-1/2 -left-8 hidden h-[2px] w-8 -translate-y-1/2 overflow-hidden bg-slate-800 md:block">
            <motion.div
              className="h-full w-1/2 bg-gradient-to-r from-transparent via-sky-400 to-transparent"
              animate={{ x: ['-100%', '260%'] }}
              transition={{ duration: 1.5, repeat: Infinity, ease: 'linear' }}
            />
          </div>
          <div className="pointer-events-none absolute top-1/2 -right-8 hidden h-[2px] w-8 -translate-y-1/2 overflow-hidden bg-slate-800 md:block">
            <motion.div
              className="h-full w-1/2 bg-gradient-to-r from-transparent via-blue-400 to-transparent"
              animate={{ x: ['-100%', '260%'] }}
              transition={{ duration: 1.5, repeat: Infinity, ease: 'linear', delay: 0.4 }}
            />
          </div>

          <motion.div
            initial={{ opacity: 0, scale: 0.94 }}
            whileInView={{ opacity: 1, scale: 1 }}
            viewport={{ once: true }}
            className="w-full rounded-2xl border border-blue-500/40 bg-gradient-to-b from-blue-950/90 to-slate-950/95 p-5 shadow-[0_0_50px_rgba(37,99,235,0.22)]"
          >
            <div className="mb-3 flex items-center justify-between">
              <div className="flex h-11 w-11 items-center justify-center rounded-xl bg-blue-500/25 text-blue-300">
                <Server className="h-5 w-5" />
              </div>
              <span className="inline-flex items-center gap-1 rounded-full bg-blue-500/20 px-2.5 py-0.5 font-mono text-[10px] font-bold text-blue-200">
                <Radio className="h-3 w-3 animate-pulse" />
                MQTT + WS
              </span>
            </div>
            <h3 className="text-base font-extrabold text-white">NARA Core &amp; AI Engine</h3>
            <p className="mt-1 text-xs leading-relaxed text-slate-300">
              FastAPI, HiveMQ Broker, Database 40 Materi, Gemini Vision, &amp; TTS Neural.
            </p>
            <div className="mt-3 flex flex-wrap gap-1.5 font-mono text-[10px] text-blue-200">
              <span className="rounded bg-blue-500/15 px-2 py-0.5">/bootstrap</span>
              <span className="rounded bg-blue-500/15 px-2 py-0.5">/ai/tutor</span>
              <span className="rounded bg-blue-500/15 px-2 py-0.5">/ws</span>
            </div>
          </motion.div>
        </div>

        {/* Node 3: Dashboard Web */}
        <motion.div
          initial={{ opacity: 0, x: 20 }}
          whileInView={{ opacity: 1, x: 0 }}
          viewport={{ once: true }}
          className="relative rounded-2xl border border-indigo-400/30 bg-slate-950/90 p-5 shadow-[0_0_40px_rgba(99,102,241,0.12)]"
        >
          <div className="mb-3 flex items-center justify-between">
            <div className="flex h-11 w-11 items-center justify-center rounded-xl bg-indigo-500/20 text-indigo-300">
              <Globe className="h-5 w-5" />
            </div>
            <span className="inline-flex items-center gap-1 rounded-full bg-indigo-500/20 px-2.5 py-0.5 font-mono text-[10px] font-bold text-indigo-200">
              <Sparkles className="h-3 w-3" />
              SYNC LIVE
            </span>
          </div>
          <h3 className="text-base font-extrabold text-white">Dashboard Siswa Web</h3>
          <p className="mt-1 text-xs leading-relaxed text-slate-400">
            Pairing 6-digit, remote ganti mode konsol, Coding Lab, &amp; pembahasan YouTube.
          </p>
          <div className="mt-3 flex items-center gap-2 font-mono text-[10px] text-indigo-300">
            <span className="rounded bg-white/5 px-2 py-0.5">nara.my.id</span>
            <span className="rounded bg-white/5 px-2 py-0.5">JWT + GSI</span>
          </div>
        </motion.div>
      </div>
    </div>
  );
}

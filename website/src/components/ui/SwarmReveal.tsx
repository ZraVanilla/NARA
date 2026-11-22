import { useEffect, useRef, useState } from 'react';
import { AnimatePresence, motion } from 'motion/react';

/* ══ SwarmReveal (Figma-canvas build effect — pixelui.dev/components/swarm-reveal) ══
   Multiplayer cursors actively construct the layout on a live blueprint grid:
   - Blueprint dot-grid & vertical/horizontal blue smart alignment guides
   - Figma selection boxes (#3B82F6) with 4 white corner handles + live `W × H` blue pills
   - Cursors drag each box from top-left to bottom-right to draw it out
   - `data-swarm="carry"` cards glide in from the sides carried by cursors
   - Sleek bottom status pill (`N agents building` + live progress bar) */

const COLOR_PALETTE = [
  '#EF4444', // red
  '#F59E0B', // amber
  '#10B981', // emerald
  '#06B6D4', // cyan
  '#3B82F6', // blue
  '#8B5CF6', // violet
  '#EC4899', // pink
  '#22C55E', // green
];

const MONO_PALETTE = ['#1E293B', '#334155', '#475569', '#64748B'];

interface SwarmTargetBox {
  id: number;
  x: number;
  y: number;
  w: number;
  h: number;
  mode: 'box' | 'text' | 'carry';
  color: string;
  delay: number;
  carryFromX: number;
}

export interface SwarmRevealProps {
  children: React.ReactNode;
  className?: string;
  cursors?: number;
  variant?: 'color' | 'mono';
  status?: boolean;
  /** Start immediately on mount instead of waiting for scroll into view */
  immediate?: boolean;
  /** Base draw duration per element in seconds (default 1.35s) */
  duration?: number;
  /** Stagger delay between elements in ms (default 220ms) */
  staggerMs?: number;
}

export function SwarmReveal({
  children,
  className = '',
  cursors = 12,
  variant = 'color',
  status = false,
  immediate = false,
  duration = 1.35,
  staggerMs = 220,
}: SwarmRevealProps) {
  const containerRef = useRef<HTMLDivElement | null>(null);
  const [boxes, setBoxes] = useState<SwarmTargetBox[]>([]);
  const [runId, setRunId] = useState(0);
  const [phase, setPhase] = useState<'idle' | 'building' | 'done'>('idle');
  const [totalDurationSec, setTotalDurationSec] = useState(2.4);
  const triggeredRef = useRef(false);
  const timersRef = useRef<number[]>([]);

  const clearTimers = () => {
    timersRef.current.forEach((id) => window.clearTimeout(id));
    timersRef.current = [];
  };

  const launchSwarm = () => {
    clearTimers();
    const root = containerRef.current;
    if (!root) return;

    const reduced =
      typeof window !== 'undefined' &&
      window.matchMedia?.('(prefers-reduced-motion: reduce)').matches;

    const targets = Array.from(root.querySelectorAll<HTMLElement>('[data-swarm]'));

    if (reduced || targets.length === 0) {
      targets.forEach((el) => {
        el.style.opacity = '1';
        el.style.transform = 'none';
        el.style.filter = 'none';
      });
      setPhase('done');
      return;
    }

    // Temporarily reset transforms so getBoundingClientRect measures exact final positions
    targets.forEach((el) => {
      el.style.transition = 'none';
      el.style.transform = 'none';
    });

    const rootRect = root.getBoundingClientRect();
    const palette = variant === 'mono' ? MONO_PALETTE : COLOR_PALETTE;
    const staggerSec = staggerMs / 1000;

    const measured: SwarmTargetBox[] = targets.map((el, idx) => {
      const r = el.getBoundingClientRect();
      const rawMode = el.getAttribute('data-swarm');
      const mode: 'box' | 'text' | 'carry' =
        rawMode === 'carry' ? 'carry' : rawMode === 'text' ? 'text' : 'box';
      const x = Math.round(r.left - rootRect.left);
      const y = Math.round(r.top - rootRect.top);
      const w = Math.max(24, Math.round(r.width));
      const h = Math.max(18, Math.round(r.height));
      const carryFromX = idx % 2 === 0 ? -96 : 96;

      return {
        id: idx,
        x,
        y,
        w,
        h,
        mode,
        color: palette[idx % palette.length],
        delay: idx * staggerSec,
        carryFromX,
      };
    });

    // Hide real elements until their bounding box / carry completes
    targets.forEach((el, idx) => {
      const info = measured[idx];
      el.style.transition = 'none';
      el.style.opacity = '0';
      if (info.mode === 'carry') {
        el.style.transform = `translate3d(${info.carryFromX}px, 18px, 0) rotate(${
          info.carryFromX < 0 ? -2.4 : 2.4
        }deg) scale(0.97)`;
      } else {
        el.style.transform = 'translate3d(0, 6px, 0)';
      }
    });

    const totalSec = duration + measured.length * staggerSec + 0.55;
    setTotalDurationSec(totalSec);
    setBoxes(measured);
    setPhase('building');
    setRunId((n) => n + 1);

    // Reveal each element in sync with its cursor finishing the draw/carry
    measured.forEach((info, idx) => {
      const el = targets[idx];
      const revealAtMs =
        info.mode === 'carry'
          ? Math.round(info.delay * 1000 + 140)
          : Math.round((info.delay + duration * 0.62) * 1000);

      const tid = window.setTimeout(() => {
        el.style.transition =
          info.mode === 'carry'
            ? `opacity 680ms ease, transform ${Math.round(duration * 780)}ms cubic-bezier(0.22, 1, 0.36, 1)`
            : 'opacity 620ms cubic-bezier(0.22, 1, 0.36, 1), transform 620ms cubic-bezier(0.22, 1, 0.36, 1)';
        el.style.opacity = '1';
        el.style.transform = 'none';
      }, revealAtMs);
      timersRef.current.push(tid);
    });

    const doneTid = window.setTimeout(() => {
      setPhase('done');
    }, Math.round(totalSec * 1000));
    timersRef.current.push(doneTid);
  };

  useEffect(() => {
    const root = containerRef.current;
    if (!root) return;

    if (immediate) {
      if (!triggeredRef.current) {
        triggeredRef.current = true;
        const t = window.setTimeout(launchSwarm, 120);
        timersRef.current.push(t);
      }
      return () => clearTimers();
    }

    const io = new IntersectionObserver(
      ([entry]) => {
        if (entry.isIntersecting && !triggeredRef.current) {
          triggeredRef.current = true;
          launchSwarm();
        }
      },
      { threshold: 0.12 },
    );
    io.observe(root);
    return () => {
      io.disconnect();
      clearTimers();
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [immediate]);

  const activeAgentCount = Math.max(boxes.length, Math.min(cursors, 16));

  return (
    <div ref={containerRef} className={`relative ${className}`}>
      {/* Real Content */}
      {children}

      {/* Blueprint Grid + Figma Guide Lines + Selection Bounding Boxes + Cursors */}
      <AnimatePresence>
        {phase === 'building' && (
          <motion.div
            key={runId}
            aria-hidden="true"
            initial={{ opacity: 0 }}
            animate={{ opacity: 1 }}
            exit={{ opacity: 0 }}
            transition={{ duration: 0.45 }}
            className="pointer-events-none absolute inset-0 z-30 overflow-hidden"
          >
            {/* 1. Blueprint Dot-Grid Overlay */}
            <div
              className="absolute inset-0"
              style={{
                backgroundImage:
                  'radial-gradient(rgba(59, 130, 246, 0.28) 1px, transparent 1px)',
                backgroundSize: '20px 20px',
              }}
            />

            {/* 2. Vertical & Horizontal Figma Smart Alignment Guide Lines */}
            {boxes.slice(0, 8).map((b) => (
              <div key={`guides-${b.id}`}>
                <motion.div
                  initial={{ opacity: 0, scaleY: 0 }}
                  animate={{ opacity: [0, 0.5, 0.35, 0], scaleY: 1 }}
                  transition={{ duration: duration + 0.45, delay: b.delay * 0.7 }}
                  style={{ left: b.x }}
                  className="absolute top-0 bottom-0 w-px origin-top bg-blue-500/45"
                />
                <motion.div
                  initial={{ opacity: 0, scaleY: 0 }}
                  animate={{ opacity: [0, 0.45, 0.3, 0], scaleY: 1 }}
                  transition={{ duration: duration + 0.45, delay: b.delay * 0.7 }}
                  style={{ left: b.x + b.w }}
                  className="absolute top-0 bottom-0 w-px origin-top bg-blue-500/35"
                />
                <motion.div
                  initial={{ opacity: 0, scaleX: 0 }}
                  animate={{ opacity: [0, 0.4, 0.25, 0], scaleX: 1 }}
                  transition={{ duration: duration + 0.45, delay: b.delay * 0.7 }}
                  style={{ top: b.y }}
                  className="absolute right-0 left-0 h-px origin-left bg-blue-500/30"
                />
              </div>
            ))}

            {/* 3. Figma Bounding Boxes (with 4 white corner handles + W × H pill) & Dragging Cursors */}
            {boxes.map((b) => (
              <div key={`box-${b.id}`}>
                {/* Selection Frame drawing from top-left to bottom-right */}
                <motion.div
                  initial={
                    b.mode === 'carry'
                      ? {
                          x: b.x + b.carryFromX,
                          y: b.y + 18,
                          width: b.w,
                          height: b.h,
                          rotate: b.carryFromX < 0 ? -2.4 : 2.4,
                          opacity: 0,
                        }
                      : {
                          x: b.x,
                          y: b.y,
                          width: 12,
                          height: 12,
                          opacity: 0,
                        }
                  }
                  animate={
                    b.mode === 'carry'
                      ? {
                          x: b.x,
                          y: b.y,
                          width: b.w,
                          height: b.h,
                          rotate: 0,
                          opacity: [0, 1, 1, 0],
                        }
                      : {
                          x: b.x,
                          y: b.y,
                          width: b.w,
                          height: b.h,
                          opacity: [0, 1, 1, 0],
                        }
                  }
                  transition={{
                    duration: duration + 0.35,
                    delay: b.delay,
                    times: [0, 0.14, 0.84, 1],
                    ease: [0.22, 1, 0.36, 1],
                  }}
                  className="absolute top-0 left-0 border border-blue-500 bg-blue-500/[0.04] shadow-[0_0_24px_rgba(59,130,246,0.18)]"
                >
                  {/* 4 Figma white corner handles */}
                  <span className="absolute -top-[3.5px] -left-[3.5px] h-[7px] w-[7px] border border-blue-500 bg-white" />
                  <span className="absolute -top-[3.5px] -right-[3.5px] h-[7px] w-[7px] border border-blue-500 bg-white" />
                  <span className="absolute -bottom-[3.5px] -left-[3.5px] h-[7px] w-[7px] border border-blue-500 bg-white" />
                  <span className="absolute -right-[3.5px] -bottom-[3.5px] h-[7px] w-[7px] border border-blue-500 bg-white" />

                  {/* Blue W × H Dimension Pill */}
                  <span className="absolute -bottom-6 left-1/2 -translate-x-1/2 rounded bg-[#3B82F6] px-1.5 py-0.5 font-mono text-[10px] font-bold whitespace-nowrap text-white shadow-sm">
                    {b.w} × {b.h}
                  </span>
                </motion.div>

                {/* Colored Cursor dragging the corner / carrying the card */}
                <motion.div
                  initial={
                    b.mode === 'carry'
                      ? {
                          x: b.x + b.carryFromX + b.w * 0.5,
                          y: b.y + 18 + b.h * 0.5,
                          opacity: 0,
                          scale: 0.8,
                        }
                      : {
                          x: b.x,
                          y: b.y,
                          opacity: 0,
                          scale: 0.8,
                        }
                  }
                  animate={
                    b.mode === 'carry'
                      ? {
                          x: [
                            b.x + b.carryFromX + b.w * 0.5,
                            b.x + b.w * 0.5,
                            b.x + b.w * 0.5 + 16,
                          ],
                          y: [
                            b.y + 18 + b.h * 0.5,
                            b.y + b.h * 0.5,
                            b.y + b.h * 0.5 + 12,
                          ],
                          opacity: [0, 1, 1, 0],
                          scale: [0.8, 1, 1, 0.75],
                        }
                      : {
                          x: [b.x, b.x + b.w, b.x + b.w + 18],
                          y: [b.y, b.y + b.h, b.y + b.h + 14],
                          opacity: [0, 1, 1, 0],
                          scale: [0.8, 1, 1, 0.75],
                        }
                  }
                  transition={{
                    duration: duration + 0.35,
                    delay: b.delay,
                    times: [0, 0.76, 1],
                    ease: [0.22, 1, 0.36, 1],
                  }}
                  className="absolute top-0 left-0"
                >
                  <svg
                    width="18"
                    height="18"
                    viewBox="0 0 24 24"
                    fill={b.color}
                    stroke="#ffffff"
                    strokeWidth="2"
                    className="drop-shadow-[0_2px_6px_rgba(0,0,0,0.45)]"
                  >
                    <path d="M5.5 3.21V20.8c0 .45.54.67.85.35l4.86-4.86a.5.5 0 0 1 .35-.15h6.87a.5.5 0 0 0 .35-.85L6.35 2.86a.5.5 0 0 0-.85.35Z" />
                  </svg>
                </motion.div>
              </div>
            ))}
          </motion.div>
        )}
      </AnimatePresence>

      {/* Bottom Floating Status Pill (exact PixelUI style: overlapping dots + "N agents building" + progress bar) */}
      {status && (
        <div className="mt-6 flex justify-center">
          <button
            type="button"
            onClick={launchSwarm}
            className="inline-flex items-center gap-2.5 rounded-full border border-neutral-200 bg-neutral-950/90 px-3.5 py-1.5 font-mono text-[11px] font-semibold text-neutral-200 shadow-lg backdrop-blur-md transition hover:border-blue-400"
          >
            <span className="flex -space-x-1">
              {(variant === 'mono' ? MONO_PALETTE : COLOR_PALETTE).slice(0, 4).map((c) => (
                <span
                  key={c}
                  className="h-2.5 w-2.5 rounded-full ring-1 ring-neutral-950"
                  style={{ backgroundColor: c }}
                />
              ))}
            </span>
            <span>
              {phase === 'building'
                ? `${activeAgentCount} agents building`
                : `Replay ${activeAgentCount} agents`}
            </span>
            <span className="h-1 w-14 overflow-hidden rounded-full bg-white/15">
              {phase === 'building' ? (
                <motion.span
                  key={`bar-${runId}`}
                  initial={{ scaleX: 0 }}
                  animate={{ scaleX: 1 }}
                  transition={{ duration: totalDurationSec, ease: 'linear' }}
                  className="block h-full w-full origin-left rounded-full bg-blue-400"
                />
              ) : (
                <span className="block h-full w-full rounded-full bg-emerald-400" />
              )}
            </span>
          </button>
        </div>
      )}
    </div>
  );
}

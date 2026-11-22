import { AnimatePresence, motion } from 'motion/react';

/* ══ Vertical Strips Page Transition (inspired by pagetransition.framer.website) ══
   A wave of vertical columns wipes across the viewport (scaleY 0 → 1 from bottom)
   to cover the outgoing route, swaps the page cleanly at the midpoint, then
   peels upward (scaleY 1 → 0 from top) to unveil the incoming page. */

export type StripPhase = 'idle' | 'covering' | 'revealing';

interface VerticalStripsTransitionProps {
  phase: StripPhase;
  strips?: number;
}

export function VerticalStripsTransition({
  phase,
  strips = 7,
}: VerticalStripsTransitionProps) {
  const active = phase !== 'idle';

  return (
    <AnimatePresence>
      {active && (
        <div
          aria-hidden="true"
          className="pointer-events-none fixed inset-0 z-[100] grid overflow-hidden"
          style={{ gridTemplateColumns: `repeat(${strips}, minmax(0, 1fr))` }}
        >
          {Array.from({ length: strips }, (_, i) => {
            const delay = i * 0.045;
            const isCovering = phase === 'covering';
            return (
              <motion.div
                key={i}
                initial={{ scaleY: 0 }}
                animate={{ scaleY: isCovering ? 1 : 0 }}
                transition={{
                  duration: 0.46,
                  delay,
                  ease: [0.76, 0, 0.24, 1],
                }}
                style={{
                  transformOrigin: isCovering ? 'bottom center' : 'top center',
                }}
                className="relative h-full w-[101%] bg-gradient-to-b from-[#071029] via-[#122d7a] to-[#1e56f0] shadow-[inset_-1px_0_0_rgba(255,255,255,0.06)]"
              />
            );
          })}

          {/* Subtle center brand mark while fully covered */}
          <motion.div
            initial={{ opacity: 0, scale: 0.92 }}
            animate={{ opacity: phase === 'covering' ? 1 : 0, scale: phase === 'covering' ? 1 : 0.96 }}
            transition={{ duration: 0.25, delay: phase === 'covering' ? 0.18 : 0 }}
            className="pointer-events-none fixed inset-0 flex items-center justify-center"
          >
            <img
              src="/nara-logo-white.png"
              alt=""
              className="h-9 w-auto drop-shadow-[0_0_30px_rgba(56,189,248,0.55)]"
            />
          </motion.div>
        </div>
      )}
    </AnimatePresence>
  );
}

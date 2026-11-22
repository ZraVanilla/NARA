import { useRef, useState } from 'react';
import { motion, useMotionValue, useSpring, useTransform } from 'motion/react';
import { clsx, type ClassValue } from 'clsx';
import { twMerge } from 'tailwind-merge';

export function cn(...inputs: ClassValue[]) {
  return twMerge(clsx(inputs));
}

/** Aceternity-inspired Dual Volumetric Spotlight */
export function DualSpotlight() {
  return (
    <div className="pointer-events-none absolute inset-0 overflow-hidden">
      <div
        className="nara-spotlight-anim absolute -top-44 -left-32 h-[540px] w-[540px] rounded-full blur-[120px]"
        style={{
          background:
            'radial-gradient(circle, rgba(37,99,235,0.42) 0%, rgba(56,189,248,0.16) 45%, transparent 72%)',
        }}
      />
      <div
        className="nara-spotlight-anim absolute -top-32 -right-32 h-[500px] w-[500px] rounded-full blur-[120px]"
        style={{
          animationDelay: '-4s',
          background:
            'radial-gradient(circle, rgba(56,189,248,0.34) 0%, rgba(99,102,241,0.18) 45%, transparent 72%)',
        }}
      />
    </div>
  );
}

/** Aceternity-inspired Animated SVG Background Beams */
export function BackgroundBeams() {
  return (
    <svg
      className="pointer-events-none absolute inset-0 h-full w-full opacity-45"
      viewBox="0 0 1440 720"
      fill="none"
      preserveAspectRatio="none"
      aria-hidden="true"
    >
      <defs>
        <linearGradient id="beam-grad-1" x1="0%" y1="0%" x2="100%" y2="0%">
          <stop offset="0%" stopColor="#38bdf8" stopOpacity="0" />
          <stop offset="50%" stopColor="#38bdf8" stopOpacity="0.85" />
          <stop offset="100%" stopColor="#2563eb" stopOpacity="0" />
        </linearGradient>
        <linearGradient id="beam-grad-2" x1="0%" y1="0%" x2="100%" y2="0%">
          <stop offset="0%" stopColor="#818cf8" stopOpacity="0" />
          <stop offset="50%" stopColor="#60a5fa" stopOpacity="0.75" />
          <stop offset="100%" stopColor="#38bdf8" stopOpacity="0" />
        </linearGradient>
      </defs>

      {[
        { d: 'M-100 140 C 320 60, 620 260, 1540 120', grad: 'url(#beam-grad-1)', dur: 7, delay: 0 },
        { d: 'M-100 320 C 420 440, 880 180, 1540 360', grad: 'url(#beam-grad-2)', dur: 9, delay: 1.5 },
        { d: 'M-100 540 C 380 420, 960 620, 1540 460', grad: 'url(#beam-grad-1)', dur: 8, delay: 3 },
      ].map((beam, i) => (
        <g key={i}>
          <path d={beam.d} stroke="rgba(148,163,184,0.08)" strokeWidth="1.2" />
          <motion.path
            d={beam.d}
            stroke={beam.grad}
            strokeWidth="2"
            strokeLinecap="round"
            initial={{ pathLength: 0.18, pathOffset: 0 }}
            animate={{ pathOffset: [0, 1] }}
            transition={{
              duration: beam.dur,
              repeat: Infinity,
              ease: 'linear',
              delay: beam.delay,
            }}
          />
        </g>
      ))}
    </svg>
  );
}

/** UIArc / PixelUI / Kedhar Cursor-Tracking Spotlight Bento Card */
export function SpotlightCard({
  children,
  className,
  spotlightColor = 'rgba(56, 189, 248, 0.16)',
}: {
  children: React.ReactNode;
  className?: string;
  spotlightColor?: string;
}) {
  const ref = useRef<HTMLDivElement | null>(null);
  const [pos, setPos] = useState({ x: 0, y: 0, opacity: 0 });

  function handleMouseMove(e: React.MouseEvent<HTMLDivElement>) {
    if (!ref.current) return;
    const rect = ref.current.getBoundingClientRect();
    setPos({
      x: e.clientX - rect.left,
      y: e.clientY - rect.top,
      opacity: 1,
    });
  }

  return (
    <motion.div
      ref={ref}
      onMouseMove={handleMouseMove}
      onMouseLeave={() => setPos((p) => ({ ...p, opacity: 0 }))}
      initial={{ opacity: 0, y: 18 }}
      whileInView={{ opacity: 1, y: 0 }}
      viewport={{ once: true, amount: 0.2 }}
      transition={{ duration: 0.45, ease: [0.22, 1, 0.36, 1] }}
      className={cn(
        'group relative overflow-hidden rounded-3xl border border-white/10 bg-slate-900/70 p-6 backdrop-blur-md transition-colors hover:border-sky-400/30',
        className,
      )}
    >
      <div
        className="pointer-events-none absolute -inset-px rounded-3xl transition-opacity duration-300"
        style={{
          opacity: pos.opacity,
          background: `radial-gradient(420px circle at ${pos.x}px ${pos.y}px, ${spotlightColor}, transparent 60%)`,
        }}
      />
      <div className="relative z-10 h-full">{children}</div>
    </motion.div>
  );
}

/** Aceternity / Details.so Rotating Luminous Border Beam CTA Button */
export function BorderBeamButton({
  children,
  onClick,
  className,
}: {
  children: React.ReactNode;
  onClick?: () => void;
  className?: string;
}) {
  return (
    <button
      type="button"
      onClick={onClick}
      className={cn(
        'group relative inline-flex overflow-hidden rounded-2xl p-[1.5px] focus:outline-none',
        className,
      )}
    >
      <span
        className="nara-beam-spin absolute inset-[-180%] bg-[conic-gradient(from_90deg_at_50%_50%,#1e3a8a_0%,#38bdf8_45%,#60a5fa_55%,#1e3a8a_100%)]"
        aria-hidden="true"
      />
      <span className="relative inline-flex h-full w-full items-center justify-center gap-2 rounded-[14.5px] bg-gradient-to-b from-blue-600 to-blue-700 px-6 py-3.5 text-sm font-extrabold text-white shadow-inner transition group-hover:from-blue-500 group-hover:to-blue-600">
        {children}
      </span>
    </button>
  );
}

/** Aceternity / Kedhar 3D Interactive Tilt Card Wrapper */
export function Tilt3DWrapper({
  children,
  className,
}: {
  children: React.ReactNode;
  className?: string;
}) {
  const ref = useRef<HTMLDivElement | null>(null);
  const mx = useMotionValue(0);
  const my = useMotionValue(0);

  const rotateX = useSpring(useTransform(my, [-0.5, 0.5], [8, -8]), {
    stiffness: 180,
    damping: 20,
  });
  const rotateY = useSpring(useTransform(mx, [-0.5, 0.5], [-10, 10]), {
    stiffness: 180,
    damping: 20,
  });

  function handleMove(e: React.MouseEvent<HTMLDivElement>) {
    if (!ref.current) return;
    const rect = ref.current.getBoundingClientRect();
    mx.set((e.clientX - rect.left) / rect.width - 0.5);
    my.set((e.clientY - rect.top) / rect.height - 0.5);
  }

  function handleLeave() {
    mx.set(0);
    my.set(0);
  }

  return (
    <div style={{ perspective: 1200 }} className={className}>
      <motion.div
        ref={ref}
        onMouseMove={handleMove}
        onMouseLeave={handleLeave}
        style={{ rotateX, rotateY, transformStyle: 'preserve-3d' }}
        className="w-full"
      >
        {children}
      </motion.div>
    </div>
  );
}

/** Infinite Horizontal Tech & Curriculum Marquee */
export function InfiniteMarquee({ items }: { items: { label: string; tag?: string }[] }) {
  const doubled = [...items, ...items];
  return (
    <div className="relative overflow-hidden py-4 [mask-image:linear-gradient(to_right,transparent,black_10%,black_90%,transparent)]">
      <div className="nara-marquee-track gap-3">
        {doubled.map((item, idx) => (
          <div
            key={`${item.label}-${idx}`}
            className="flex shrink-0 items-center gap-2 rounded-full border border-white/10 bg-white/[0.04] px-4 py-2 text-xs font-semibold text-slate-300 backdrop-blur-sm"
          >
            <span className="h-1.5 w-1.5 rounded-full bg-sky-400 shadow-[0_0_8px_#38bdf8]" />
            <span>{item.label}</span>
            {item.tag && (
              <span className="rounded-md bg-blue-500/20 px-1.5 py-0.5 font-mono text-[10px] font-bold text-sky-300">
                {item.tag}
              </span>
            )}
          </div>
        ))}
      </div>
    </div>
  );
}

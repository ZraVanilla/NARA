import { useCallback, useEffect, useRef, useState } from 'react';

const GLYPHS = '!@#$%&*+-=<>░▒▓■□▪▫◇';

interface ScrambleTextProps {
  text: string;
  className?: string;
}

/** Signature Zen Agency ScrambleText micro-interaction on hover */
export function ScrambleText({ text, className = '' }: ScrambleTextProps) {
  const [display, setDisplay] = useState(text);
  const rafRef = useRef<number>(0);

  useEffect(() => {
    setDisplay(text);
    return () => cancelAnimationFrame(rafRef.current);
  }, [text]);

  const trigger = useCallback(() => {
    cancelAnimationFrame(rafRef.current);
    const start = performance.now();
    const duration = 260;

    const tick = (now: number) => {
      const progress = Math.min(1, (now - start) / duration);
      const revealed = Math.floor(progress * text.length);
      const next = text
        .split('')
        .map((ch, idx) => {
          if (/\s/.test(ch) || idx < revealed) return ch;
          return GLYPHS[Math.floor(Math.random() * GLYPHS.length)];
        })
        .join('');
      setDisplay(progress >= 1 ? text : next);
      if (progress < 1) {
        rafRef.current = requestAnimationFrame(tick);
      }
    };

    rafRef.current = requestAnimationFrame(tick);
  }, [text]);

  return (
    <span onMouseEnter={trigger} className={className}>
      {display}
    </span>
  );
}

import { useEffect, useRef, type RefObject } from 'react';

export function useLandingHandoff(landingRef: RefObject<HTMLDivElement | null>) {
  const pose = useRef({ strength: 0 });
  const paintMascot = useRef<((strength: number) => void) | null>(null);

  useEffect(() => {
    const landing = landingRef.current;
    if (!landing) return;

    const preference = window.matchMedia('(prefers-reduced-motion: no-preference)');
    let active = true;
    let dispose: (() => void) | undefined;
    function load() {
      if (!landing || !preference.matches || dispose) return;
      void import('./landingHandoff').then(({ animateLandingHandoff }) => {
        if (!active || !preference.matches || dispose) return;
        dispose = animateLandingHandoff(landing, (strength) => {
          if (pose.current.strength === strength) return;
          pose.current.strength = strength;
          paintMascot.current?.(strength);
        });
      }).catch(() => {});
    }

    load();
    preference.addEventListener('change', load);
    return () => {
      active = false;
      preference.removeEventListener('change', load);
      dispose?.();
    };
  }, [landingRef]);

  return { pose, paintMascot };
}

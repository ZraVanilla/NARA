import { gsap } from 'gsap';
import { ScrollTrigger } from 'gsap/ScrollTrigger';

gsap.registerPlugin(ScrollTrigger);

interface PixelPoint {
  x: number;
  y: number;
  size: number;
}

function readPixelRow(row: HTMLElement, layer: DOMRect) {
  const rect = row.getBoundingClientRect();
  const columns = row.children.length;
  const gap = parseFloat(getComputedStyle(row).columnGap) || 0;
  const size = (rect.width - gap * (columns - 1)) / columns;
  return Array.from({ length: columns }, (_, index): PixelPoint => ({
    x: rect.left - layer.left + index * (size + gap) + size / 2,
    y: rect.top - layer.top + size / 2,
    size,
  }));
}

export function animateLandingHandoff(landing: HTMLElement, setMascotPose: (strength: number) => void) {
  const pose = { strength: 0 };
  const hero = landing.querySelector('.landing-hero');
  const art = landing.querySelector('.landing-stage-art');
  const fan = landing.querySelector('.landing-fan');
  const demo = landing.querySelector('.landing-demo-section');
  const output = landing.querySelector('.landing-output');
  const source = landing.querySelector<HTMLElement>('.landing-stage-pixels');
  const destination = landing.querySelector<HTMLElement>('.landing-pixel-result');
  const layer = landing.querySelector('.landing-pixel-flight');
  const pixels = [...landing.querySelectorAll<HTMLElement>('.landing-flight-pixel')];
  if (!hero || !art || !fan || !demo || !output || !source || !destination || !layer) return;

  const media = gsap.matchMedia();
  media.add({ motionAllowed: '(prefers-reduced-motion: no-preference)', compact: '(max-width: 680px)' }, ({ conditions }) => {
    if (!conditions?.motionAllowed) return;
    const compact = !!conditions.compact;
    let origins: PixelPoint[] = [];
    let destinations: PixelPoint[] = [];
    let railX = 0;
    let railSize = 0;
    const frame = { travel: 0 };
    const clamp = gsap.utils.clamp(0, 1);
    const interpolate = gsap.utils.interpolate;
    const smooth = gsap.parseEase('power2.inOut');

    function measure() {
      if (!source || !destination || !layer || !demo) return;
      const layerBox = layer.getBoundingClientRect();
      origins = readPixelRow(source, layerBox);
      destinations = readPixelRow(destination, layerBox);
      const section = demo.firstElementChild?.getBoundingClientRect();
      const gutter = section ? layerBox.right - section.right : 18;
      railX = layerBox.width - gutter / 2;
      railSize = Math.min(25, gutter * 0.72);
    }

    function paintPixels() {
      pixels.forEach((pixel, index) => {
        const from = origins[index];
        const to = destinations[index];
        if (!from || !to) return;
        const phase = clamp((frame.travel - index * 0.036) / 0.73);
        const opacity = Math.min(clamp(phase * 9), clamp((1 - phase) * 8));
        pixel.style.opacity = String(opacity);
        if (opacity === 0) return;
        // Cross at the two output rows, leaving the headings and controls unobstructed.
        const departure = smooth(clamp(phase / 0.26));
        const descent = smooth(clamp((phase - 0.16) / 0.57));
        const arrival = smooth(clamp((phase - 0.71) / 0.29));
        const x = interpolate(interpolate(from.x, railX, departure), to.x, arrival);
        const y = interpolate(from.y, to.y, descent);
        const size = interpolate(interpolate(from.size, railSize, departure), to.size, arrival) / 24;
        pixel.style.transform = `translate3d(${x}px, ${y}px, 0) translate(-50%, -50%) scale(${size})`;
      });
    }

    const timeline = gsap.timeline();
    timeline
      .to(pose, { strength: 1, duration: 0.32, ease: 'power2.inOut' }, 0)
      .to(pose, { strength: 0.4, duration: 0.44, ease: 'power2.out' }, 0.48)
      .to(art, { y: compact ? 12 : 40, scale: compact ? 0.99 : 1.045, ease: 'power1.inOut', duration: 0.68 }, 0)
      .to(fan, { '--landing-fan-spread': compact ? 1.045 : 1.10, ease: 'power1.inOut', duration: 0.68 }, 0)
      .to(frame, { travel: 1, duration: 0.82, ease: 'none' }, 0.13)
      .to(output, { '--landing-arrival': 0.7, duration: 0.24, ease: 'power2.out' }, 0.63)
      .to(output, { '--landing-arrival': 0, duration: 0.25, ease: 'power2.inOut' }, 0.88);
    function paint() {
      setMascotPose(pose.strength);
      paintPixels();
    }
    timeline.eventCallback('onUpdate', paint);
    measure();
    ScrollTrigger.create({
      animation: timeline,
      trigger: hero,
      start: compact ? 'top top' : 'top top+=12',
      endTrigger: destination,
      end: compact ? 'center 69%' : 'center 67%',
      scrub: 0.24,
      onRefresh: () => { measure(); paint(); },
    });

    return () => {
      pose.strength = 0;
      setMascotPose(0);
      pixels.forEach((pixel) => {
        pixel.style.removeProperty('opacity');
        pixel.style.removeProperty('transform');
      });
    };
  });

  return () => media.revert();
}

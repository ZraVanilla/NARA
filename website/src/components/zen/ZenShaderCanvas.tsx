import { useEffect, useRef } from 'react';

export interface ShaderPalette {
  id: string;
  name: string;
  primary: [number, number, number];
  secondary: [number, number, number];
  accentHex: string;
  cardBg: string;
  cardText: string;
}

export const SHADER_PALETTES: ShaderPalette[] = [
  {
    id: 'cobalt',
    name: 'NARA Blue',
    primary: [0.12, 0.34, 0.94],
    secondary: [0.22, 0.74, 0.97],
    accentHex: '#1E56F0',
    cardBg: '#1E56F0',
    cardText: '#FFFFFF',
  },
  {
    id: 'lime',
    name: 'Zen Lime',
    primary: [0.58, 0.98, 0.08],
    secondary: [0.78, 1.0, 0.45],
    accentHex: '#9EFF00',
    cardBg: '#9EFF00',
    cardText: '#0A0A0A',
  },
  {
    id: 'violet',
    name: 'Nova Violet',
    primary: [0.49, 0.23, 0.93],
    secondary: [0.22, 0.74, 0.97],
    accentHex: '#7C3AED',
    cardBg: '#7C3AED',
    cardText: '#FFFFFF',
  },
  {
    id: 'emerald',
    name: 'Mint Pulse',
    primary: [0.06, 0.73, 0.51],
    secondary: [0.22, 0.85, 0.92],
    accentHex: '#10B981',
    cardBg: '#10B981',
    cardText: '#04120D',
  },
];

const VERT_SRC = `
attribute vec2 aPos;
varying vec2 vUv;
void main() {
  vUv = aPos * 0.5 + 0.5;
  gl_Position = vec4(aPos, 0.0, 1.0);
}
`;

// Real-time Novatrix Studio Light + Nova Ring + Chromatic Rim WebGL Fragment Shader
const FRAG_SRC = `
precision highp float;
varying vec2 vUv;
uniform vec2 uRes;
uniform float uTime;
uniform vec2 uPointer;
uniform float uGlow;
uniform vec3 uPrimary;
uniform vec3 uSecondary;

float bell(float x, float c, float w) {
  float d = (x - c) / max(w, 0.001);
  return exp(-d * d);
}

void main() {
  vec2 uv = vUv;
  float aspect = uRes.x / max(uRes.y, 1.0);

  // Subtle liquid studio drift
  vec2 drift = vec2(
    sin(uTime * 0.35 + uv.y * 3.2) * 0.014,
    cos(uTime * 0.26 + uv.x * 3.8) * 0.014
  );
  vec2 pUv = uv + drift;

  // Deep obsidian studio backdrop
  vec3 color = vec3(0.018, 0.022, 0.036);

  // Flowing silk light ribbons (Novatrix studio atmosphere)
  float wave1 = sin(pUv.x * 3.4 + uTime * 0.45 + sin(pUv.y * 2.5 - uTime * 0.25)) * 0.5 + 0.5;
  float wave2 = cos(pUv.x * 2.2 - uTime * 0.32 + cos(pUv.y * 3.1 + uTime * 0.22)) * 0.5 + 0.5;
  float ribbonA = bell(pUv.y, 0.48 + (wave1 - 0.5) * 0.32, 0.22) * (0.45 + 0.55 * wave1);
  float ribbonB = bell(pUv.y, 0.56 + (wave2 - 0.5) * 0.36, 0.26) * (0.40 + 0.60 * wave2);

  color += uPrimary * ribbonA * 0.42 * uGlow;
  color += uSecondary * ribbonB * 0.28 * uGlow;

  // Interactive Novatrix Nova Ring & Lens Glow following pointer
  vec2 center = mix(vec2(0.5, 0.5), uPointer, 0.45);
  vec2 d = uv - center;
  d.x *= aspect;
  float dist = length(d);
  float angle = atan(d.y, d.x);

  float shimmer = 1.0 + 0.14 * sin(angle * 6.0 + uTime * 1.4) + 0.08 * sin(angle * 11.0 - uTime * 2.1);
  float ringR = 0.26 + 0.015 * sin(uTime * 0.9);
  float ring = exp(-pow((dist - ringR) / 0.048, 2.0)) * shimmer;
  float novaCore = exp(-pow(dist / 0.18, 2.0)) * 0.35;

  // Chromatic dispersion fringe on the ring
  float ringR_r = exp(-pow((dist - (ringR + 0.008)) / 0.042, 2.0));
  float ringR_b = exp(-pow((dist - (ringR - 0.008)) / 0.042, 2.0));
  vec3 chromatic = vec3(ringR_r * uSecondary.r, ring * mix(uPrimary.g, uSecondary.g, 0.5), ringR_b * uPrimary.b);

  color += chromatic * 0.62 * uGlow;
  color += mix(uPrimary, vec3(1.0), 0.35) * novaCore * 0.48 * uGlow;

  // Edge studio light reflections
  float edgeLight = bell(uv.x, 0.04, 0.24) + bell(uv.x, 0.96, 0.24);
  color += mix(uPrimary, uSecondary, 0.5) * edgeLight * 0.09 * uGlow;

  // Subtle vignette
  float vig = smoothstep(1.15, 0.22, length((uv - 0.5) * vec2(aspect * 0.72, 1.0)));
  color *= mix(0.45, 1.0, vig);

  gl_FragColor = vec4(color, 1.0);
}
`;

interface ZenShaderCanvasProps {
  palette: ShaderPalette;
  speed: number;
  glow: number;
}

export function ZenShaderCanvas({ palette, speed, glow }: ZenShaderCanvasProps) {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const propsRef = useRef({ palette, speed, glow });
  propsRef.current = { palette, speed, glow };

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const gl = canvas.getContext('webgl', { antialias: false, alpha: false, powerPreference: 'high-performance' });
    if (!gl) return;

    function compile(type: number, src: string) {
      const s = gl!.createShader(type);
      if (!s) return null;
      gl!.shaderSource(s, src);
      gl!.compileShader(s);
      if (!gl!.getShaderParameter(s, gl!.COMPILE_STATUS)) {
        gl!.deleteShader(s);
        return null;
      }
      return s;
    }

    const vs = compile(gl.VERTEX_SHADER, VERT_SRC);
    const fs = compile(gl.FRAGMENT_SHADER, FRAG_SRC);
    if (!vs || !fs) return;

    const prog = gl.createProgram();
    if (!prog) return;
    gl.attachShader(prog, vs);
    gl.attachShader(prog, fs);
    gl.linkProgram(prog);
    if (!gl.getProgramParameter(prog, gl.LINK_STATUS)) return;
    gl.useProgram(prog);

    const buf = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, buf);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 1, -1, -1, 1, 1, 1]), gl.STATIC_DRAW);

    const aPos = gl.getAttribLocation(prog, 'aPos');
    gl.enableVertexAttribArray(aPos);
    gl.vertexAttribPointer(aPos, 2, gl.FLOAT, false, 0, 0);

    const uRes = gl.getUniformLocation(prog, 'uRes');
    const uTime = gl.getUniformLocation(prog, 'uTime');
    const uPointer = gl.getUniformLocation(prog, 'uPointer');
    const uGlow = gl.getUniformLocation(prog, 'uGlow');
    const uPrimary = gl.getUniformLocation(prog, 'uPrimary');
    const uSecondary = gl.getUniformLocation(prog, 'uSecondary');

    let targetX = 0.5;
    let targetY = 0.5;
    let curX = 0.5;
    let curY = 0.5;
    let simTime = 0;
    let lastTs = performance.now();
    let raf = 0;

    function resize() {
      if (!canvas || !gl) return;
      const dpr = Math.min(window.devicePixelRatio || 1, 1.5);
      const w = Math.max(1, Math.floor(canvas.clientWidth * dpr));
      const h = Math.max(1, Math.floor(canvas.clientHeight * dpr));
      if (canvas.width !== w || canvas.height !== h) {
        canvas.width = w;
        canvas.height = h;
      }
      gl.viewport(0, 0, w, h);
    }

    function onPointerMove(e: PointerEvent) {
      if (!canvas) return;
      const rect = canvas.getBoundingClientRect();
      targetX = Math.max(0, Math.min(1, (e.clientX - rect.left) / Math.max(rect.width, 1)));
      targetY = Math.max(0, Math.min(1, 1 - (e.clientY - rect.top) / Math.max(rect.height, 1)));
    }

    function onPointerLeave() {
      targetX = 0.5;
      targetY = 0.5;
    }

    function frame(ts: number) {
      const dt = Math.min((ts - lastTs) / 1000, 0.05);
      lastTs = ts;
      const { palette: pal, speed: spd, glow: glw } = propsRef.current;

      simTime += dt * spd;
      curX += (targetX - curX) * Math.min(1, dt * 6);
      curY += (targetY - curY) * Math.min(1, dt * 6);

      resize();
      gl!.uniform2f(uRes, canvas!.width, canvas!.height);
      gl!.uniform1f(uTime, simTime);
      gl!.uniform2f(uPointer, curX, curY);
      gl!.uniform1f(uGlow, glw);
      gl!.uniform3fv(uPrimary, pal.primary);
      gl!.uniform3fv(uSecondary, pal.secondary);
      gl!.drawArrays(gl!.TRIANGLE_STRIP, 0, 4);

      raf = requestAnimationFrame(frame);
    }

    window.addEventListener('pointermove', onPointerMove, { passive: true });
    window.addEventListener('pointerleave', onPointerLeave);
    window.addEventListener('resize', resize);
    resize();
    raf = requestAnimationFrame(frame);

    return () => {
      cancelAnimationFrame(raf);
      window.removeEventListener('pointermove', onPointerMove);
      window.removeEventListener('pointerleave', onPointerLeave);
      window.removeEventListener('resize', resize);
      gl.deleteProgram(prog);
      gl.deleteShader(vs);
      gl.deleteShader(fs);
      gl.deleteBuffer(buf);
    };
  }, []);

  return (
    <canvas
      ref={canvasRef}
      aria-hidden="true"
      className="pointer-events-none absolute inset-0 h-full w-full"
    />
  );
}

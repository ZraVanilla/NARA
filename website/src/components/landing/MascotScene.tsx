import { useEffect, useRef, useState, type RefObject } from 'react';
import * as THREE from 'three';
import { gsap } from 'gsap';

import { createMascot, lightMascot } from './mascotModel';

interface MascotSceneProps {
  run: number;
  pose: RefObject<{ strength: number }>;
  paintMascot: RefObject<((strength: number) => void) | null>;
}

export default function MascotScene({ run, pose, paintMascot }: MascotSceneProps) {
  const mountRef = useRef<HTMLDivElement>(null);
  const reactToRun = useRef<(() => void) | null>(null);
  const [ready, setReady] = useState(false);

  useEffect(() => {
    const mount = mountRef.current;
    if (!mount) return;

    let renderer: THREE.WebGLRenderer;
    try {
      renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    } catch {
      return;
    }
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 1.7));
    renderer.toneMapping = THREE.ACESFilmicToneMapping;
    renderer.toneMappingExposure = 1.06;
    mount.appendChild(renderer.domElement);

    const scene = new THREE.Scene();
    const camera = new THREE.OrthographicCamera(-2, 2, 2, -2, 0.1, 30);
    camera.position.set(0, 0.5, 8);
    camera.lookAt(0, 0.24, 0);
    lightMascot(scene);

    const { mascot, head, eyes, paw } = createMascot();
    mascot.rotation.set(0.02, -0.13, -0.055);
    const scrollRig = new THREE.Group();
    scrollRig.add(mascot);
    scene.add(scrollRig);
    const render = () => renderer.render(scene, camera);
    paintMascot.current = (strength) => {
      scrollRig.rotation.set(strength * 0.22, strength * 0.32, strength * -0.045);
      scrollRig.position.set(strength * 0.16, strength * -0.12, 0);
      scrollRig.scale.setScalar(1 + strength * 0.025);
      render();
    };
    const size = () => {
      const { clientWidth: width, clientHeight: height } = mount;
      if (!width || !height) return;
      const vertical = 2.04;
      camera.left = -vertical * width / height;
      camera.right = vertical * width / height;
      camera.top = vertical;
      camera.bottom = -vertical;
      camera.updateProjectionMatrix();
      renderer.setSize(width, height, false);
      render();
    };
    const resize = new ResizeObserver(size);
    resize.observe(mount);
    size();
    paintMascot.current(pose.current.strength);
    setReady(true);

    const motion = gsap.matchMedia();
    motion.add('(prefers-reduced-motion: no-preference)', () => {
      const headTilt = head.rotation.z;
      const pawTilt = paw.rotation.z;
      const wristTurn = paw.rotation.y;
      const wave = gsap.timeline({ onUpdate: render, delay: 0.2 });
      wave.from(mascot.position, { y: -0.14, duration: 0.55, ease: 'power2.out' })
        .to(head.rotation, { z: headTilt + 0.085, duration: 0.28, ease: 'sine.inOut' }, 0.12)
        .to(paw.rotation, { z: pawTilt - 0.24, y: wristTurn + 0.24, duration: 0.19, repeat: 3, yoyo: true, ease: 'sine.inOut' }, 0.17)
        .to(eyes.map((eye) => eye.scale), { y: 0.08, duration: 0.075, repeat: 1, yoyo: true, ease: 'sine.inOut' }, 0.51)
        .to(head.rotation, { z: headTilt, duration: 0.42, ease: 'sine.out' }, 0.76);
      const nod = gsap.timeline({ paused: true, onUpdate: render });
      nod.to(head.rotation, { x: -0.055, duration: 0.11, ease: 'sine.out' })
        .to(head.rotation, { x: 0.15, duration: 0.19, ease: 'sine.inOut' })
        .to(head.rotation, { x: 0, duration: 0.37, ease: 'power2.out' });
      reactToRun.current = () => { nod.restart(); };
      return () => {
        reactToRun.current = null;
        nod.kill();
        wave.kill();
      };
    });

    function onLost(event: Event) {
      event.preventDefault();
      setReady(false);
    }
    function onRestored() {
      size();
      setReady(true);
    }
    renderer.domElement.addEventListener('webglcontextlost', onLost);
    renderer.domElement.addEventListener('webglcontextrestored', onRestored);

    return () => {
      paintMascot.current = null;
      motion.revert();
      resize.disconnect();
      const geometries = new Set<THREE.BufferGeometry>();
      const materials = new Set<THREE.Material>();
      mascot.traverse((object) => {
        if (!(object instanceof THREE.Mesh)) return;
        geometries.add(object.geometry);
        materials.add(object.material);
      });
      geometries.forEach((geometry) => geometry.dispose());
      materials.forEach((material) => material.dispose());
      renderer.domElement.removeEventListener('webglcontextlost', onLost);
      renderer.domElement.removeEventListener('webglcontextrestored', onRestored);
      renderer.dispose();
      renderer.domElement.remove();
    };
  }, [paintMascot, pose]);

  useEffect(() => {
    if (run > 0) reactToRun.current?.();
  }, [run]);

  return <div className="landing-mascot-canvas" data-ready={ready} ref={mountRef} aria-hidden="true" />;
}

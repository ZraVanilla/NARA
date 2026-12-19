import * as THREE from 'three';

export type MascotSkin = 'default' | 'sd' | 'smp' | 'sma' | 'smk';

const uniformColors: Record<Exclude<MascotSkin, 'default'>, string> = {
  sd: '#bc3843', smp: '#202d53', sma: '#747d8a', smk: '#174d53',
};

const headTilts: Record<MascotSkin, [number, number, number]> = {
  default: [0, -0.025, 0.075],
  sd: [-0.015, -0.015, 0.11],
  smp: [0, -0.025, 0.085],
  sma: [-0.018, 0.025, 0.045],
  smk: [0.064, 0.014, 0.052],
};

export function createMascot(skin: MascotSkin = 'default') {
  const mascot = new THREE.Group();
  const matte = (color: string) => new THREE.MeshStandardMaterial({ color, roughness: 0.94 });
  const blue = matte('#2255d8');
  const shade = matte('#1741a3');
  const ivory = matte('#edf3e8');
  const ink = matte('#142744');
  const inside = matte('#adcbf5');
  const eyelid = matte('#193971');
  const uniform = skin === 'default' ? blue : matte(uniformColors[skin]);
  const shirt = skin === 'default' ? blue : skin === 'smk' ? uniform : ivory;
  const sphere = new THREE.SphereGeometry(1, 24, 16);
  const box = new THREE.BoxGeometry(1, 1, 1);

  function mesh(parent: THREE.Group, geometry: THREE.BufferGeometry, material: THREE.Material, x: number, y: number, z: number, w = 1, h = 1, d = 1, tilt = 0) {
    const item = new THREE.Mesh(geometry, material);
    item.position.set(x, y, z);
    item.scale.set(w, h, d);
    item.rotation.z = tilt;
    parent.add(item);
    return item;
  }

  function relief(parent: THREE.Group, outline: THREE.Shape, material: THREE.Material, z: number, depth: number, bevel: number) {
    return mesh(parent, new THREE.ExtrudeGeometry(outline, {
      depth, bevelEnabled: bevel > 0, bevelThickness: bevel, bevelSize: bevel, bevelSegments: 3, curveSegments: 12,
    }), material, 0, 0, z);
  }

  const tail = new THREE.Shape();
  tail.moveTo(0.38, -1.15);
  tail.quadraticCurveTo(1.40, -1.04, 1.72, 0.08);
  tail.quadraticCurveTo(1.30, 0.32, 1.04, -0.24);
  tail.quadraticCurveTo(0.83, -0.62, 0.38, -0.72);
  tail.closePath();
  relief(mascot, tail, shade, -0.40, 0.42, 0.10);
  const tip = new THREE.Shape();
  tip.moveTo(1.39, 0.17);
  tip.quadraticCurveTo(1.61, 0.25, 1.79, 0.13);
  tip.quadraticCurveTo(1.76, -0.03, 1.59, -0.30);
  tip.lineTo(1.45, -0.22);
  tip.lineTo(1.40, -0.30);
  tip.lineTo(1.20, -0.16);
  tip.quadraticCurveTo(1.27, 0.02, 1.39, 0.17);
  relief(mascot, tip, ivory, -0.32, 0.45, 0.039);

  mesh(mascot, sphere, shirt, 0, -0.57, 0, 0.61, 0.67, 0.47);
  if (skin === 'default') {
    mesh(mascot, sphere, ivory, 0, -0.60, 0.37, 0.35, 0.42, 0.12);
  } else {
    mesh(mascot, sphere, uniform, 0, -1.02, 0.03, 0.55, 0.26, 0.46);
    mesh(mascot, box, ink, 0, -0.87, 0.43, 0.83, 0.058, 0.09);
    if (skin !== 'smk') {
      const collar = new THREE.Shape();
      collar.moveTo(-0.24, -0.15); collar.lineTo(0, -0.33); collar.lineTo(0.24, -0.15);
      collar.lineTo(0.19, -0.37); collar.lineTo(0, -0.30); collar.lineTo(-0.19, -0.37); collar.closePath();
      relief(mascot, collar, inside, 0.422, 0.04, 0.017);
      const tie = new THREE.Shape();
      tie.moveTo(-0.06, -0.28); tie.lineTo(0.06, -0.28); tie.lineTo(0.10, -0.66);
      tie.lineTo(0, -0.77); tie.lineTo(-0.10, -0.66); tie.closePath();
      relief(mascot, tie, uniform, 0.482, 0.02, 0.018);
    }
  }

  for (const side of [-1, 1]) {
    if (skin !== 'default') mesh(mascot, sphere, uniform, side * 0.31, -1.10, 0.20, 0.28, 0.24, 0.32);
    mesh(mascot, sphere, skin === 'default' ? shade : ink, side * 0.34, -1.28, 0.35, 0.29, 0.16, 0.33, side * 0.12);
  }
  mesh(mascot, sphere, shirt, -0.53, -0.52, 0.13, 0.19, 0.31, 0.20, -0.39);
  mesh(mascot, sphere, blue, -0.64, -0.67, 0.28, 0.165, 0.21, 0.17, -0.39);
  const paw = new THREE.Group();
  paw.position.set(0.53, -0.48, 0.18);
  paw.rotation.set(0.16, 0.12, skin === 'default' ? -0.92 : skin === 'sd' ? -0.84 : -0.52);
  mascot.add(paw);
  mesh(paw, sphere, shirt, 0, 0.10, 0.03, 0.185, 0.26, 0.17);
  mesh(paw, sphere, blue, 0, 0.27, 0.09, 0.19, 0.21, 0.15);
  if (skin === 'default') {
    mesh(paw, sphere, ivory, 0, 0.25, 0.231, 0.078, 0.064, 0.016);
    for (const x of [-0.067, 0, 0.067]) mesh(paw, sphere, ivory, x, 0.35, 0.218, 0.022, 0.024, 0.014);
  }

  const head = new THREE.Group();
  head.position.y = 0.58;
  head.rotation.set(...headTilts[skin]);
  mascot.add(head);

  for (const side of [-1, 1]) {
    const ear = new THREE.Shape();
    ear.moveTo(0.42, 0.49);
    ear.quadraticCurveTo(0.52, 0.98, 0.87, 1.38);
    ear.quadraticCurveTo(0.97, 1.49, 1.03, 1.34);
    if (side === -1) {
      ear.lineTo(1.13, 1.11); ear.lineTo(0.96, 1.04); ear.lineTo(1.19, 0.96);
    }
    ear.quadraticCurveTo(1.30, 0.69, 1.19, 0.37);
    ear.quadraticCurveTo(0.80, 0.29, 0.42, 0.49);
    const earMesh = relief(head, ear, shade, -0.18, 0.40, 0.039);
    earMesh.scale.x = side;
    const patch = new THREE.Shape();
    patch.moveTo(0.63, 0.62);
    patch.quadraticCurveTo(0.75, 0.98, 0.91, 1.21);
    patch.quadraticCurveTo(0.96, 1.25, 0.99, 1.15);
    patch.quadraticCurveTo(1.12, 0.83, 1.08, 0.56);
    patch.lineTo(0.63, 0.62);
    const patchMesh = relief(head, patch, inside, 0.223, 0.023, 0.018);
    patchMesh.scale.x = side;
  }

  const face = new THREE.Shape();
  face.moveTo(0, 0.75);
  face.bezierCurveTo(0.51, 0.77, 0.94, 0.60, 1.07, 0.22);
  face.lineTo(1.24, -0.15);
  face.lineTo(1.13, -0.35);
  face.quadraticCurveTo(0.84, -0.64, 0, -0.68);
  face.quadraticCurveTo(-0.84, -0.64, -1.13, -0.35);
  face.lineTo(-1.24, -0.15);
  face.lineTo(-1.07, 0.22);
  face.bezierCurveTo(-0.94, 0.60, -0.51, 0.77, 0, 0.75);
  relief(head, face, blue, -0.44, 0.87, 0.14);

  const muzzle = new THREE.Shape();
  muzzle.moveTo(-1.10, -0.19);
  muzzle.quadraticCurveTo(-0.72, -0.07, -0.31, -0.23);
  muzzle.quadraticCurveTo(0, -0.34, 0.31, -0.23);
  muzzle.quadraticCurveTo(0.72, -0.07, 1.10, -0.19);
  muzzle.lineTo(1.02, -0.34);
  muzzle.quadraticCurveTo(0.67, -0.60, 0, -0.61);
  muzzle.quadraticCurveTo(-0.67, -0.60, -1.02, -0.34);
  muzzle.closePath();
  relief(head, muzzle, ivory, 0.51, 0.052, 0.05);

  const eyes: THREE.Group[] = [];
  for (const side of [-1, 1]) {
    const eye = new THREE.Group();
    eye.position.set(side * 0.40, side === 1 ? 0.116 : 0.10, 0.563);
    eye.rotation.z = side * -0.13;
    head.add(eye);
    eyes.push(eye);
    mesh(eye, sphere, ivory, 0, 0, 0, 0.203, 0.242, 0.055);
    mesh(eye, sphere, ink, 0.024, -0.01, 0.047, 0.123, 0.158, 0.035);
    mesh(eye, box, ivory, -0.011, 0.047, 0.078, 0.031, 0.031, 0.014, 0.08);
    const outerLid = new THREE.QuadraticBezierCurve3(
      new THREE.Vector3(side * 0.105, 0.176, 0.034),
      new THREE.Vector3(side * 0.171, 0.098, 0.042),
      new THREE.Vector3(side * 0.215, 0.143, 0.03),
    );
    mesh(eye, new THREE.TubeGeometry(outerLid, 12, 0.016, 6), eyelid, 0, 0, 0);
    mesh(head, sphere, ivory, side * 0.40, side === 1 ? 0.465 : 0.414, 0.55, 0.105, 0.032, 0.025, side * 0.16);
    for (const y of [-0.165, -0.255]) mesh(head, box, ivory, side * 1.10, y, 0.56, 0.15, 0.034, 0.037, side * 0.15);
  }
  const nose = new THREE.Shape();
  nose.moveTo(-0.115, -0.275); nose.quadraticCurveTo(0, -0.22, 0.115, -0.275);
  nose.quadraticCurveTo(0.095, -0.37, 0, -0.38); nose.quadraticCurveTo(-0.095, -0.37, -0.115, -0.275);
  relief(head, nose, ink, 0.61, 0.037, 0.021);
  const smile = new THREE.CubicBezierCurve3(new THREE.Vector3(-0.154, -0.445, 0.625), new THREE.Vector3(-0.06, -0.53, 0.631), new THREE.Vector3(0.117, -0.508, 0.626), new THREE.Vector3(0.186, -0.398, 0.616));
  mesh(head, new THREE.TubeGeometry(smile, 16, 0.019, 7), ink, 0, 0, 0);

  if (skin === 'sd') {
    mesh(head, sphere, uniform, 0, 0.78, 0.20, 0.47, 0.23, 0.45, -0.06);
    mesh(head, sphere, uniform, 0, 0.65, 0.50, 0.48, 0.073, 0.33, -0.045);
    mesh(head, box, ivory, 0, 0.80, 0.662, 0.18, 0.095, 0.022, -0.06);
    mesh(head, box, uniform, 0, 0.825, 0.675, 0.176, 0.046, 0.015, -0.06);
  }
  if (skin === 'smk') {
    mesh(mascot, box, inside, -0.26, -0.47, 0.44, 0.15, 0.035, 0.015);
    const laptop = new THREE.Group();
    laptop.position.set(0.03, -0.99, 0.79);
    laptop.rotation.y = -0.08;
    mascot.add(laptop);
    mesh(laptop, box, ink, 0, 0, 0, 0.98, 0.055, 0.62);
    const lid = mesh(laptop, box, matte('#30455f'), 0, 0.26, 0.30, 0.97, 0.52, 0.067);
    lid.rotation.x = -0.16;
    mesh(laptop, box, inside, 0, 0.27, 0.344, 0.095, 0.095, 0.017, Math.PI / 4);
    mesh(mascot, sphere, blue, -0.57, -0.90, 1.04, 0.14, 0.12, 0.14);
    mesh(mascot, sphere, blue, 0.59, -0.86, 1.04, 0.14, 0.12, 0.14);
  }

  return { mascot, head, eyes, paw };
}

export function lightMascot(scene: THREE.Scene) {
  scene.add(new THREE.HemisphereLight('#f1f4fa', '#526184', 1.75));
  const key = new THREE.DirectionalLight('#fff4e7', 2.15);
  key.position.set(-3, 6, 5);
  scene.add(key);
  const rim = new THREE.DirectionalLight('#aecaff', 1.25);
  rim.position.set(4, 3, -4);
  scene.add(rim);
}

'use strict';

window.createTractor = function createTractor(THREE, scene) {
  const root = new THREE.Group();
  root.position.set(6, 0, -1);
  scene.add(root);

  const paint = new THREE.MeshStandardMaterial({ color: '#537f3e', roughness: .55, metalness: .12 });
  const bonnetPaint = new THREE.MeshStandardMaterial({ color: '#70964f', roughness: .53, metalness: .1 });
  const trim = new THREE.MeshStandardMaterial({ color: '#303a34', roughness: .77 });
  const tires = new THREE.MeshStandardMaterial({ color: '#292c29', roughness: .98 });
  const treads = new THREE.MeshStandardMaterial({ color: '#393d38', roughness: .98 });
  const redRim = new THREE.MeshStandardMaterial({ color: '#c04439', roughness: .5, metalness: .13 });
  const bolts = new THREE.MeshStandardMaterial({ color: '#ded3b2', roughness: .45, metalness: .35 });
  const glass = new THREE.MeshStandardMaterial({
    color: '#c5e3e1',
    roughness: .22,
    transparent: true,
    opacity: .62,
    side: THREE.DoubleSide,
    depthWrite: false
  });
  const wheelParts = [];
  const hitchMaterial = new THREE.MeshStandardMaterial({ color: '#414944', roughness: .56, metalness: .32 });

  function box(width, height, depth, material, x, y, z, parent = root) {
    const mesh = new THREE.Mesh(new THREE.BoxGeometry(width, height, depth), material);
    mesh.position.set(x, y, z);
    parent.add(mesh);
    return mesh;
  }

  function addWheel(x, z, radius, width, rimRadius) {
    const mount = new THREE.Group();
    mount.position.set(x, radius, z);
    root.add(mount);
    const rollingWheel = new THREE.Group();
    mount.add(rollingWheel);
    wheelParts.push({ mesh: rollingWheel, mount, radius, front: z < 0 });

    const tire = new THREE.Mesh(new THREE.CylinderGeometry(radius * .89, radius * .89, width, 32), tires);
    tire.rotation.z = Math.PI / 2;
    rollingWheel.add(tire);
    const shoulder = new THREE.Mesh(new THREE.TorusGeometry(radius * .8, radius * .09, 8, 32), tires);
    shoulder.rotation.y = Math.PI / 2;
    rollingWheel.add(shoulder);
    const treadGeometry = new THREE.BoxGeometry(width * 1.015, .073, .09);
    const treadLugs = new THREE.InstancedMesh(treadGeometry, treads, 32);
    const lugTransform = new THREE.Object3D();
    for (let block = 0; block < 32; block++) {
      const angle = block * Math.PI / 16;
      lugTransform.position.set(0, Math.cos(angle) * radius * .94, Math.sin(angle) * radius * .94);
      lugTransform.rotation.set(angle, 0, 0);
      lugTransform.updateMatrix();
      treadLugs.setMatrixAt(block, lugTransform.matrix);
    }
    treadLugs.instanceMatrix.needsUpdate = true;
    rollingWheel.add(treadLugs);

    for (const side of [-1, 1]) {
      const face = side * width * .46;
      const rim = new THREE.Mesh(new THREE.CylinderGeometry(rimRadius, rimRadius, width * .19, 20), redRim);
      rim.rotation.z = Math.PI / 2;
      rim.position.x = face;
      rollingWheel.add(rim);
      const rimRing = new THREE.Mesh(new THREE.TorusGeometry(rimRadius * .79, .032, 6, 20), redRim);
      rimRing.rotation.y = Math.PI / 2;
      rimRing.position.x = face + side * width * .11;
      rollingWheel.add(rimRing);
      const hub = new THREE.Mesh(new THREE.CylinderGeometry(rimRadius * .24, rimRadius * .27, width * .23, 10), bolts);
      hub.rotation.z = Math.PI / 2;
      hub.position.x = face + side * width * .14;
      rollingWheel.add(hub);
    }
    const studMesh = new THREE.InstancedMesh(new THREE.SphereGeometry(.026, 6, 5), bolts, 12);
    const studTransform = new THREE.Object3D();
    let boltIndex = 0;
    for (const side of [-1, 1]) {
      const face = side * width * .46;
      for (let bolt = 0; bolt < 6; bolt++) {
        const angle = bolt * Math.PI / 3;
        studTransform.position.set(face + side * width * .13, Math.sin(angle) * rimRadius * .51, Math.cos(angle) * rimRadius * .51);
        studTransform.updateMatrix();
        studMesh.setMatrixAt(boltIndex++, studTransform.matrix);
      }
    }
    studMesh.instanceMatrix.needsUpdate = true;
    rollingWheel.add(studMesh);
  }

  // Approximate reference proportions: 4.27 × 2.48 × 2.95 m; 2.42 m wheelbase.
  addWheel(-1.035, 1.21, .76, .42, .40);
  addWheel(1.035, 1.21, .76, .42, .40);
  addWheel(-.99, -1.21, .55, .35, .30);
  addWheel(.99, -1.21, .55, .35, .30);

  box(1.43, .42, 3.27, trim, 0, .91, .01);
  box(1.47, .3, 2.48, paint, 0, 1.11, .03);
  box(1.4, .65, 1.78, bonnetPaint, 0, 1.57, -.68);
  box(1.22, .17, .83, paint, 0, 1.98, -.9);
  box(1.18, .12, .64, trim, 0, 1.16, -1.75);
  box(.82, .47, .055, trim, 0, 1.49, -1.593);
  for (let row = 0; row < 7; row++) box(.68, .022, .02, bolts, 0, 1.31 + row * .055, -1.627);

  const headlights = new THREE.MeshStandardMaterial({ color: '#fff1cb', emissive: '#ffd892', emissiveIntensity: .45 });
  for (const side of [-1, 1]) box(.24, .15, .09, headlights, side * .51, 1.76, -1.6);
  box(.21, .73, .2, trim, -.5, 2.26, -1.09);
  const exhaust = new THREE.Mesh(new THREE.CylinderGeometry(.065, .084, .42, 8), trim);
  exhaust.position.set(-.5, 2.49, -1.09);
  root.add(exhaust);
  box(.23, .08, .075, trim, -.5, 2.72, -1.09);

  box(1.46, .15, 1.53, paint, 0, 2.82, .77);
  box(1.25, .055, 1.29, trim, 0, 2.725, .77);
  for (const side of [-1, 1]) {
    const pillar = box(.095, 1.16, .1, paint, side * .69, 2.12, 1.34);
    pillar.rotation.x = -.035;
    const frontPillar = box(.1, 1.17, .105, paint, side * .69, 2.13, .06);
    frontPillar.rotation.x = -.12;
    box(.035, .75, 1.16, glass, side * .645, 2.15, .72);
    box(.11, .09, 1.21, paint, side * .69, 1.52, .72);
    box(.08, .09, .13, trim, side * .674, 2.35, .76);
    const arch = [];
    for (let point = 0; point <= 18; point++) {
      const angle = Math.PI * point / 18;
      arch.push(new THREE.Vector3(side * 1.025, .76 + Math.sin(angle) * .83, 1.21 + Math.cos(angle) * .83));
    }
    root.add(new THREE.Mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(arch), 32, .07, 7), paint));
    box(.11, .13, 1.81, paint, side * 1.02, 1.58, 1.19);
  }

  function hitchRod(start, end, radius = .045) {
    const from = new THREE.Vector3(...start);
    const to = new THREE.Vector3(...end);
    const direction = to.clone().sub(from);
    const link = new THREE.Mesh(new THREE.CylinderGeometry(radius, radius, direction.length(), 9), hitchMaterial);
    link.position.copy(from).add(to).multiplyScalar(.5);
    link.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), direction.normalize());
    root.add(link);
  }
  for (const side of [-1, 1]) {
    hitchRod([side * .52, .76, 1.38], [side * .79, .53, 2.63]);
    hitchRod([side * .52, .9, 1.41], [side * .71, 1.04, 2.37], .031);
  }
  hitchRod([0, 1.31, 1.4], [0, 1.04, 2.64], .049);
  const topLinkEnd = new THREE.Mesh(new THREE.CylinderGeometry(.105, .105, .15, 12), redRim);
  topLinkEnd.rotation.x = Math.PI / 2;
  topLinkEnd.position.set(0, 1.04, 2.64);
  root.add(topLinkEnd);
  box(1.28, .76, .034, glass, 0, 2.17, 1.34);
  box(1.26, .78, .034, glass, 0, 2.17, .065);
  box(1.29, .095, .09, paint, 0, 1.52, 1.32);

  const badgeCanvas = document.createElement('canvas');
  badgeCanvas.width = 360;
  badgeCanvas.height = 96;
  const badgeContext = badgeCanvas.getContext('2d');
  badgeContext.fillStyle = '#fff4dd';
  badgeContext.font = '600 58px sans-serif';
  badgeContext.fillText('415 Vario', 10, 68);
  const badgeTexture = new THREE.CanvasTexture(badgeCanvas);
  const badgeMaterial = new THREE.MeshBasicMaterial({ map: badgeTexture, transparent: true, toneMapped: false, side: THREE.DoubleSide });
  for (const side of [-1, 1]) {
    const badge = new THREE.Mesh(new THREE.PlaneGeometry(.62, .165), badgeMaterial);
    badge.position.set(side * .748, 1.61, -.69);
    badge.rotation.y = side * Math.PI / 2;
    root.add(badge);
  }

  box(.46, .14, .44, trim, 0, 1.28, .81);
  const seatBack = box(.45, .42, .12, trim, 0, 1.53, 1.01);
  seatBack.rotation.x = -.14;
  const steeringColumn = new THREE.Mesh(new THREE.CylinderGeometry(.032, .05, .42, 9), trim);
  steeringColumn.position.set(0, 1.57, .14);
  steeringColumn.rotation.x = -1.12;
  root.add(steeringColumn);
  const steeringWheel = new THREE.Mesh(new THREE.TorusGeometry(.19, .024, 7, 20), tires);
  steeringWheel.position.set(0, 1.7, .09);
  root.add(steeringWheel);
  box(.62, .32, .27, trim, 0, .65, 2.04);

  return {
    root,
    wheelParts,
    rotateWheels(distance) {
      for (const wheel of wheelParts) wheel.mesh.rotation.x += distance / wheel.radius;
    },
    steer(angle) {
      for (const wheel of wheelParts) if (wheel.front) wheel.mount.rotation.y = angle;
      steeringWheel.rotation.z = -angle * 1.8;
    }
  };
};

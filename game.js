'use strict';

const canvas = document.querySelector('#world');
const welcome = document.querySelector('#welcome');
const startButton = document.querySelector('#start-button');
const helpButton = document.querySelector('#help-button');
const hud = document.querySelector('#hud');
const tractorDashboard = document.querySelector('#tractor-dashboard');
const travelMode = document.querySelector('#travel-mode');
const interactionHint = document.querySelector('#interaction-hint');
const engineIndicator = document.querySelector('#engine-indicator');
const engineStatus = document.querySelector('#engine-status');
const tractorSpeedDisplay = document.querySelector('#tractor-speed');
const speedInteger = document.querySelector('#speed-integer');
const speedDecimal = document.querySelector('#speed-decimal');
const engineRpmDisplay = document.querySelector('#engine-rpm');
const rpmScale = document.querySelector('#rpm-scale');
const rpmNeedle = document.querySelector('#rpm-needle');
const engineHoursDisplay = document.querySelector('#engine-hours');
const gearDirectionDisplay = document.querySelector('#gear-direction');
const enginePrompt = document.querySelector('#engine-prompt');
const minimapPanel = document.querySelector('#minimap-panel');
const minimapCanvas = document.querySelector('#minimap');
const mapPosition = document.querySelector('#map-position');
const mapMode = document.querySelector('#map-mode');
const elevationRange = document.querySelector('#elevation-range');
const audioToggle = document.querySelector('#audio-toggle');
const errorMessage = document.querySelector('#error-message');
const startDescription = document.querySelector('#welcome-description');
const WORLD = Object.freeze({
  widthMeters: 4610,
  depthMeters: 4560,
  minimumElevationMeters: 269,
  maximumElevationMeters: 365.21531,
  sourceWidth: 1494,
  sourceHeight: 1477,
  pixelSizeMeters: 3.09,
  label: '4,61 × 4,56 km · 1:1'
});
const halfWorldWidth = WORLD.widthMeters / 2;
const halfWorldDepth = WORLD.depthMeters / 2;
const heightmapImage = new Image();
let terrainSamples = null;
let elevationMapResolution = { width: 0, height: 0 };
let topographyMapImage = null;
let staticMinimapCanvas = null;
const heightmapLoad = new Promise((resolve, reject) => {
  heightmapImage.addEventListener('load', () => resolve(heightmapImage), { once: true });
  heightmapImage.addEventListener('error', () => reject(new Error('Die Höhenkarte konnte nicht geladen werden.')), { once: true });
  heightmapImage.src = './assets/heightmap.png';
});

function elevationAtMeters(x, z) {
  if (!terrainSamples || !elevationMapResolution.width) return WORLD.minimumElevationMeters;
  const u = Math.max(0, Math.min(1, (x + halfWorldWidth) / WORLD.widthMeters)) * (elevationMapResolution.width - 1);
  const v = Math.max(0, Math.min(1, (z + halfWorldDepth) / WORLD.depthMeters)) * (elevationMapResolution.height - 1);
  const left = Math.floor(u);
  const top = Math.floor(v);
  const right = Math.min(left + 1, elevationMapResolution.width - 1);
  const bottom = Math.min(top + 1, elevationMapResolution.height - 1);
  const xBlend = u - left;
  const zBlend = v - top;
  const at = (row, column) => terrainSamples[row * elevationMapResolution.width + column];
  const north = at(top, left) * (1 - xBlend) + at(top, right) * xBlend;
  const south = at(bottom, left) * (1 - xBlend) + at(bottom, right) * xBlend;
  return WORLD.minimumElevationMeters + (north * (1 - zBlend) + south * zBlend) / 255 * (WORLD.maximumElevationMeters - WORLD.minimumElevationMeters);
}

function terrainHeightAt(x, z) {
  return elevationAtMeters(x, z) - WORLD.minimumElevationMeters;
}

if (!window.THREE || !window.createTractor || !window.createDiscHarrow || !window.createWorldAudio) {
  errorMessage.hidden = false;
} else {
  const THREE = window.THREE;
  const worldAudio = window.createWorldAudio();
  const minimapContext = minimapCanvas.getContext('2d');
  const scene = new THREE.Scene();
  const skyColor = new THREE.Color('#bbddea');
  scene.background = skyColor;
  scene.fog = new THREE.Fog(skyColor, 2200, 3300);

  const camera = new THREE.PerspectiveCamera(55, 1, .1, 4200);
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: false });
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 1.75));
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = 1.12;

  scene.add(new THREE.HemisphereLight('#f4fcff', '#6c8051', 1.45));
  const sun = new THREE.DirectionalLight('#fff3d7', 2.1);
  sun.position.set(-50, 75, 35);
  scene.add(sun);

  const terrainSegmentsX = 384;
  const terrainSegmentsZ = 379;
  const ground = new THREE.Mesh(
    new THREE.PlaneGeometry(WORLD.widthMeters, WORLD.depthMeters, terrainSegmentsX, terrainSegmentsZ),
    new THREE.MeshStandardMaterial({ color: '#ffffff', roughness: .94, vertexColors: true, side: THREE.DoubleSide })
  );
  ground.rotation.x = -Math.PI / 2;
  ground.position.y = -.045;
  scene.add(ground);

  const horizon = new THREE.Mesh(
    new THREE.SphereGeometry(5200, 40, 20),
    new THREE.MeshBasicMaterial({ color: '#c7e5eb', side: THREE.BackSide })
  );
  horizon.position.y = 95;
  scene.add(horizon);

  // A few low-poly tufts make the open field read clearly without hiding the ground.
  const grassGeometries = [
    new THREE.ConeGeometry(.07, .36, 3),
    new THREE.ConeGeometry(.06, .27, 3)
  ];
  const grassMaterials = [
    new THREE.MeshStandardMaterial({ color: '#77975c', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#94aa69', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#b1b26e', roughness: 1 })
  ];
  const grassPatches = [];
  grassGeometries.forEach(geometry => {
    grassMaterials.forEach((material, materialIndex) => {
      const count = materialIndex === 0 ? 620 : 390;
      const tuft = new THREE.InstancedMesh(geometry, material, count);
      const transform = new THREE.Object3D();
      for (let index = 0; index < count; index++) {
        transform.position.set((Math.random() - .5) * 320, .13, (Math.random() - .5) * 320);
        transform.rotation.set(0, Math.random() * Math.PI, (Math.random() - .5) * .24);
        const scale = .55 + Math.random() * .85;
        transform.scale.set(scale, scale, scale);
        transform.updateMatrix();
        tuft.setMatrixAt(index, transform.matrix);
      }
      tuft.instanceMatrix.needsUpdate = true;
      scene.add(tuft);
      grassPatches.push(tuft);
    });
  });

  const trunkGeometry = new THREE.CylinderGeometry(.17, .27, 2.2, 6);
  const trunkMaterial = new THREE.MeshStandardMaterial({ color: '#856549', roughness: 1 });
  const leafMaterials = [
    new THREE.MeshStandardMaterial({ color: '#778f58', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#93a866', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#819c60', roughness: 1 })
  ];
  const treeCount = 1900;
  const treeTrunks = new THREE.InstancedMesh(trunkGeometry, trunkMaterial, treeCount);
  const crownGeometry = new THREE.IcosahedronGeometry(1, 1);
  const treeCrowns = [0, 1].map(() => new THREE.InstancedMesh(crownGeometry, leafMaterials[1], treeCount));
  const treeTransform = new THREE.Object3D();
  const crownOffsets = [
    { position: new THREE.Vector3(0, 2.65, 0), scale: new THREE.Vector3(1.12, 1.17, .95) },
    { position: new THREE.Vector3(.36, 2.22, .2), scale: new THREE.Vector3(.72, .77, .74) }
  ];
  function makeTree(x, z, scale = 3.5 + Math.random() * 2) {
    const treeIndex = makeTree.count++;
    treeTransform.position.set(x, 0, z);
    treeTransform.rotation.set(0, Math.random() * Math.PI * 2, 0);
    treeTransform.scale.setScalar(scale);
    treeTransform.updateMatrix();
    const trunk = new THREE.Object3D();
    trunk.position.y = 1.05;
    trunk.updateMatrix();
    treeTrunks.setMatrixAt(treeIndex, treeTransform.matrix.clone().multiply(trunk.matrix));
    for (let part = 0; part < treeCrowns.length; part++) {
      const crown = new THREE.Object3D();
      crown.position.copy(crownOffsets[part].position);
      crown.scale.copy(crownOffsets[part].scale);
      crown.updateMatrix();
      treeCrowns[part].setMatrixAt(treeIndex, treeTransform.matrix.clone().multiply(crown.matrix));
      treeCrowns[part].setColorAt(treeIndex, leafMaterials[Math.floor(Math.random() * leafMaterials.length)].color);
    }
  }
  makeTree.count = 0;
  scene.add(treeTrunks, ...treeCrowns);

  // Broad, sparse tree groups leave a long, unobstructed view across the meadow.
  const forestMapPoints = [];
  function forestPoint() {
    const side = Math.floor(Math.random() * 4);
    const halfAlong = (side % 2 === 0 ? halfWorldWidth : halfWorldDepth) - 120;
    const along = -halfAlong + Math.random() * 2 * halfAlong;
    const inset = Math.random() < .5
      ? 90 + Math.random() * 240
      : 950 + Math.random() * 350;
    if (side === 0) return { x: along, z: -halfWorldDepth + inset };
    if (side === 1) return { x: halfWorldWidth - inset, z: along };
    if (side === 2) return { x: along, z: halfWorldDepth - inset };
    return { x: -halfWorldWidth + inset, z: along };
  }
  for (let index = 0; index < treeCount; index++) {
    const point = forestPoint();
    forestMapPoints.push(point);
    makeTree(point.x, point.z, 4 + Math.random() * 2);
  }
  treeTrunks.instanceMatrix.needsUpdate = true;
  for (const crowns of treeCrowns) {
    crowns.instanceMatrix.needsUpdate = true;
    if (crowns.instanceColor) crowns.instanceColor.needsUpdate = true;
  }

  const pineCount = 2300;
  const pineTrunk = new THREE.InstancedMesh(trunkGeometry, trunkMaterial, pineCount);
  const pineGeometry = new THREE.ConeGeometry(1, 1, 7);
  const pineMaterials = [
    new THREE.MeshStandardMaterial({ color: '#516b48', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#637c50', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#425f4c', roughness: 1 })
  ];
  const pineCrowns = pineMaterials.map(material => new THREE.InstancedMesh(pineGeometry, material, pineCount));
  const pineTransform = new THREE.Object3D();
  for (let index = 0; index < pineCount; index++) {
    const point = forestPoint();
    forestMapPoints.push(point);
    const scale = 4 + Math.random() * 2;
    pineTransform.position.set(point.x, 0, point.z);
    pineTransform.rotation.set(0, Math.random() * Math.PI * 2, 0);
    pineTransform.scale.setScalar(scale);
    pineTransform.updateMatrix();
    const trunkTransform = new THREE.Object3D();
    trunkTransform.position.y = 1.05;
    trunkTransform.scale.set(.83, 1, .83);
    trunkTransform.updateMatrix();
    pineTrunk.setMatrixAt(index, pineTransform.matrix.clone().multiply(trunkTransform.matrix));
    for (let level = 0; level < pineCrowns.length; level++) {
      const crown = new THREE.Object3D();
      crown.position.y = 1.8 + level * .83;
      crown.scale.set(1.47 - level * .17, 2.2 - level * .12, 1.47 - level * .17);
      crown.updateMatrix();
      const treeColor = pineMaterials[Math.floor(Math.random() * pineMaterials.length)].color;
      pineCrowns[level].setMatrixAt(index, pineTransform.matrix.clone().multiply(crown.matrix));
      pineCrowns[level].setColorAt(index, treeColor);
    }
  }
  pineTrunk.instanceMatrix.needsUpdate = true;
  for (const crowns of pineCrowns) {
    crowns.instanceMatrix.needsUpdate = true;
    if (crowns.instanceColor) crowns.instanceColor.needsUpdate = true;
  }
  scene.add(pineTrunk, ...pineCrowns);

  const mountainCount = 24;
  const mountainGeometry = new THREE.IcosahedronGeometry(1, 1);
  const mountainMaterial = new THREE.MeshStandardMaterial({ color: '#77796d', roughness: 1, flatShading: true });
  const mountains = new THREE.InstancedMesh(mountainGeometry, mountainMaterial, mountainCount);
  const mountainTransform = new THREE.Object3D();
  const mountainMapPoints = [];
  for (let edge = 0, index = 0; edge < 4; edge++) {
    for (let section = 0; section < mountainCount / 4; section++, index++) {
      const halfAlong = (edge % 2 === 0 ? halfWorldWidth : halfWorldDepth) - 100;
      const along = -halfAlong + section * (2 * halfAlong) / (mountainCount / 4 - 1) + (Math.random() - .5) * 28;
      const inset = 35 + Math.random() * 45;
      const point = edge === 0 ? { x: along, z: -halfWorldDepth + inset }
        : edge === 1 ? { x: halfWorldWidth - inset, z: along }
          : edge === 2 ? { x: along, z: halfWorldDepth - inset }
            : { x: -halfWorldWidth + inset, z: along };
      const height = 24 + Math.random() * 36;
      mountainMapPoints.push(point);
      mountainTransform.position.set(point.x, height * .52, point.z);
      mountainTransform.rotation.set(0, Math.random() * Math.PI, 0);
      mountainTransform.scale.set(55 + Math.random() * 30, height * .48, 55 + Math.random() * 30);
      mountainTransform.updateMatrix();
      mountains.setMatrixAt(index, mountainTransform.matrix);
      mountains.setColorAt(index, new THREE.Color().setHSL(.09 + Math.random() * .04, .1, .32 + Math.random() * .12));
    }
  }
  mountains.instanceMatrix.needsUpdate = true;
  if (mountains.instanceColor) mountains.instanceColor.needsUpdate = true;
  scene.add(mountains);

  const stoneMaterial = new THREE.MeshStandardMaterial({ color: '#a89b7c', roughness: 1 });
  const stoneGeometry = new THREE.DodecahedronGeometry(1, 0);
  const stones = new THREE.InstancedMesh(stoneGeometry, stoneMaterial, 240);
  const stoneTransform = new THREE.Object3D();
  for (let index = 0; index < 240; index++) {
    const scale = .32 + Math.random() * .9;
    stoneTransform.position.set((Math.random() - .5) * (WORLD.widthMeters - 300), scale * .55, (Math.random() - .5) * (WORLD.depthMeters - 300));
    stoneTransform.scale.set(scale * 1.2, scale * .85, scale);
    stoneTransform.rotation.set(Math.random() * .6, Math.random() * Math.PI, Math.random() * .6);
    stoneTransform.updateMatrix();
    stones.setMatrixAt(index, stoneTransform.matrix);
  }
  stones.instanceMatrix.needsUpdate = true;
  scene.add(stones);

  const avatar = new THREE.Group();
  const character = new THREE.Group();
  avatar.add(character);
  scene.add(avatar);

  const shirtMaterial = new THREE.MeshStandardMaterial({ color: '#778c74', roughness: .91 });
  const trousersMaterial = new THREE.MeshStandardMaterial({ color: '#566a66', roughness: .93 });
  const skinMaterial = new THREE.MeshStandardMaterial({ color: '#dfb58e', roughness: .86 });
  const hairMaterial = new THREE.MeshStandardMaterial({ color: '#534840', roughness: 1 });
  const faceMaterial = new THREE.MeshStandardMaterial({ color: '#3d4941', roughness: .9 });

  const torso = new THREE.Mesh(new THREE.CapsuleGeometry(.29, .59, 4, 7), shirtMaterial);
  torso.position.y = 1.34;
  character.add(torso);

  const shirtHem = new THREE.Mesh(new THREE.CylinderGeometry(.3, .34, .22, 7), shirtMaterial);
  shirtHem.position.y = .97;
  character.add(shirtHem);

  const head = new THREE.Mesh(new THREE.SphereGeometry(.265, 14, 12), skinMaterial);
  head.position.set(0, 1.91, -.015);
  character.add(head);

  const hair = new THREE.Mesh(new THREE.SphereGeometry(.271, 12, 8, 0, Math.PI * 2, 0, Math.PI * .54), hairMaterial);
  hair.position.set(0, 1.98, 0);
  hair.rotation.x = -.08;
  character.add(hair);

  const nose = new THREE.Mesh(new THREE.SphereGeometry(.047, 7, 6), skinMaterial);
  nose.position.set(0, 1.87, -.256);
  nose.scale.z = .67;
  character.add(nose);

  for (const eyeX of [-.09, .09]) {
    const eye = new THREE.Mesh(new THREE.SphereGeometry(.025, 6, 5), faceMaterial);
    eye.position.set(eyeX, 1.927, -.243);
    character.add(eye);
  }

  const legGeometry = new THREE.CapsuleGeometry(.115, .69, 3, 6);
  const footGeometry = new THREE.BoxGeometry(.24, .14, .37);
  const legPivots = [];
  const footMaterial = new THREE.MeshStandardMaterial({ color: '#ddcdb0', roughness: .9 });
  for (const side of [-1, 1]) {
    const leg = new THREE.Group();
    leg.position.set(side * .17, .8, 0);
    const lower = new THREE.Mesh(legGeometry, trousersMaterial);
    lower.position.y = -.34;
    leg.add(lower);
    const foot = new THREE.Mesh(footGeometry, footMaterial);
    foot.position.set(0, -.73, -.095);
    leg.add(foot);
    character.add(leg);
    legPivots.push(leg);
  }

  const armGeometry = new THREE.CapsuleGeometry(.095, .47, 3, 6);
  const armPivots = [];
  for (const side of [-1, 1]) {
    const arm = new THREE.Group();
    arm.position.set(side * .36, 1.55, -.015);
    arm.rotation.z = side * -.08;
    const sleeve = new THREE.Mesh(armGeometry, shirtMaterial);
    sleeve.position.y = -.28;
    arm.add(sleeve);
    const hand = new THREE.Mesh(new THREE.SphereGeometry(.1, 8, 7), skinMaterial);
    hand.position.y = -.58;
    arm.add(hand);
    character.add(arm);
    armPivots.push(arm);
  }

  const shadowTextureSource = document.createElement('canvas');
  shadowTextureSource.width = 64;
  shadowTextureSource.height = 64;
  const shadowContext = shadowTextureSource.getContext('2d');
  const shadowGradient = shadowContext.createRadialGradient(32, 32, 2, 32, 32, 31);
  shadowGradient.addColorStop(0, 'rgba(31, 52, 33, .30)');
  shadowGradient.addColorStop(.5, 'rgba(31, 52, 33, .16)');
  shadowGradient.addColorStop(1, 'rgba(31, 52, 33, 0)');
  shadowContext.fillStyle = shadowGradient;
  shadowContext.fillRect(0, 0, 64, 64);
  const shadow = new THREE.Mesh(
    new THREE.PlaneGeometry(2.1, 1.3),
    new THREE.MeshBasicMaterial({ map: new THREE.CanvasTexture(shadowTextureSource), transparent: true, depthWrite: false })
  );
  shadow.rotation.x = -Math.PI / 2;
  shadow.position.y = .013;
  scene.add(shadow);

  const tractor = window.createTractor(THREE, scene);
  const harrow = window.createDiscHarrow(THREE, scene, tractor, terrainHeightAt);
  const player = {
    position: new THREE.Vector3(2.5, 0, 0),
    velocityX: 0,
    velocityZ: 0,
    jumpSpeed: 0,
    onGround: true,
    walking: false,
    heading: 0,
    inVehicle: false
  };
  avatar.scale.setScalar(.85);
  avatar.position.copy(player.position);

  const keys = new Set();
  const cameraOrbit = { yaw: 0, pitch: .25, distance: 42, target: new THREE.Vector3(0, 0, 0) };
  const storedHours = (() => {
    try {
      return Math.max(0, Number(localStorage.getItem('offene-weite-engine-hours')) || 0);
    } catch {
      return 0;
    }
  })();
  const tractorControls = {
    speed: 0,
    steering: 0,
    engineRunning: false,
    direction: 1,
    engineRpm: 0,
    engineStartSeconds: 1,
    engineHours: storedHours,
    timeSinceHourSave: 0
  };
  const MAX_TRACTOR_SPEED = 100 / 3.6;
  const ENGINE_HOURS_STORAGE_KEY = 'offene-weite-engine-hours';
  let lastMinimapRender = -1;
  let lastEngineHourUpdate = performance.now();

  function persistEngineHours() {
    try {
      localStorage.setItem(ENGINE_HOURS_STORAGE_KEY, tractorControls.engineHours.toFixed(4));
    } catch {
      // The live counter still works when storage is unavailable.
    }
  }

  function updateDashboard(delta) {
    const now = performance.now();
    const elapsedSeconds = Math.max(0, (now - lastEngineHourUpdate) / 1000);
    lastEngineHourUpdate = now;
    const speedKmh = THREE.MathUtils.clamp(Math.abs(tractorControls.speed) * 3.6, 0, 100);
    const displayedKmh = Math.round(speedKmh * 10) / 10;
    speedInteger.textContent = String(Math.floor(displayedKmh));
    speedDecimal.textContent = ',' + (Math.round(displayedKmh * 10) % 10);
    tractorSpeedDisplay.setAttribute('aria-label', 'Geschwindigkeit ' + displayedKmh.toFixed(1).replace('.', ',') + ' Kilometer pro Stunde');

    const throttleDemand = player.inVehicle && tractorControls.engineRunning
      && (keys.has('KeyW') || keys.has('ArrowUp'));
    let targetRpm = 0;
    if (tractorControls.engineRunning) {
      targetRpm = tractorControls.engineStartSeconds < 1.2 ? 1000 : throttleDemand || speedKmh > .5 ? 1800 : 800;
      tractorControls.engineStartSeconds += elapsedSeconds;
    }
    tractorControls.engineRpm += (targetRpm - tractorControls.engineRpm) * (1 - Math.exp(-6 * elapsedSeconds));
    const rpm = Math.round(tractorControls.engineRpm / 10) * 10;
    const rpmPercent = THREE.MathUtils.clamp(rpm / 2400, 0, 1);
    engineRpmDisplay.textContent = rpm.toLocaleString('de-DE');
    rpmNeedle.style.left = 'calc(' + (rpmPercent * 100) + '% - 2px)';
    rpmScale.setAttribute('aria-valuenow', String(rpm));
    engineIndicator.classList.toggle('running', tractorControls.engineRunning);
    engineStatus.textContent = tractorControls.engineRunning ? 'MOTOR LÄUFT' : 'MOTOR AUS';
    engineHoursDisplay.textContent = tractorControls.engineHours.toFixed(2).replace('.', ',') + ' h';
    gearDirectionDisplay.textContent = tractorControls.direction > 0 ? 'F · VORWÄRTS' : 'R · RÜCKWÄRTS';
    tractorDashboard.hidden = !player.inVehicle;
    if (!player.inVehicle) return;

    enginePrompt.textContent = !tractorControls.engineRunning
      ? 'ENTER · Motor starten'
      : Math.abs(tractorControls.speed) > .4
        ? 'W · Beschleunigen   ·   S · Bremsen   ·   ENTER · nach Stillstand stoppen'
        : 'W · Fahren   ·   SPACE · Richtung wechseln   ·   ENTER · Motor stoppen';

    if (tractorControls.engineRunning) {
      tractorControls.engineHours += elapsedSeconds / 3600;
      tractorControls.timeSinceHourSave += elapsedSeconds;
      if (tractorControls.timeSinceHourSave >= 10) {
        tractorControls.timeSinceHourSave = 0;
        persistEngineHours();
      }
    }
  }
  window.addEventListener('pagehide', persistEngineHours);

  function formatCoordinate(value) {
    const rounded = (Math.round(value * 10) / 10).toFixed(1);
    return rounded.startsWith('-') ? `−${rounded.slice(1)}` : `+${rounded}`;
  }

  function drawMinimap() {
    const context = minimapContext;
    const size = minimapCanvas.width;
    const inset = 12;
    const mapWidth = size - inset * 2;
    const mapHeight = Math.round(mapWidth * WORLD.depthMeters / WORLD.widthMeters);
    const mapLeft = (size - mapWidth) / 2;
    const mapTop = (size - mapHeight) / 2;
    const centerX = mapLeft + mapWidth / 2;
    const centerZ = mapTop + mapHeight / 2;
    context.clearRect(0, 0, size, size);
    if (topographyMapImage) context.putImageData(topographyMapImage, mapLeft, mapTop);
    else {
      context.fillStyle = '#a5bb78';
      context.fillRect(mapLeft, mapTop, mapWidth, mapHeight);
    }
    const unitsToPixels = mapWidth / WORLD.widthMeters;

    context.save();
    context.beginPath();
    context.rect(mapLeft, mapTop, mapWidth, mapHeight);
    context.clip();
    for (let grid = -2000; grid <= 2000; grid += 1000) {
      const positionX = centerX + grid * unitsToPixels;
      const positionZ = centerZ + grid * unitsToPixels;
      context.strokeStyle = 'rgba(57, 77, 53, .16)';
      context.lineWidth = 1;
      context.beginPath();
      context.moveTo(positionX, mapTop);
      context.lineTo(positionX, mapTop + mapHeight);
      context.moveTo(mapLeft, positionZ);
      context.lineTo(mapLeft + mapWidth, positionZ);
      context.stroke();
    }
    context.fillStyle = '#365b40';
    context.beginPath();
    for (const point of forestMapPoints) {
      const x = centerX + point.x * unitsToPixels;
      const y = centerZ + point.z * unitsToPixels;
      context.arc(x, y, 1.05 + ((Math.round(point.x * point.z) & 1) ? .5 : 0), 0, Math.PI * 2);
    }
    context.fill();
    context.fillStyle = '#59645b';
    context.beginPath();
    for (const point of mountainMapPoints) {
      const x = centerX + point.x * unitsToPixels;
      const y = centerZ + point.z * unitsToPixels;
      context.moveTo(x, y - 3.2);
      context.lineTo(x - 3.2, y + 2.5);
      context.lineTo(x + 3.2, y + 2.5);
      context.closePath();
    }
    context.fill();

    let detachedToolPoint = null;
    if (!harrow.attached) {
      const toolX = centerX + THREE.MathUtils.clamp(harrow.position.x, -halfWorldWidth, halfWorldWidth) * unitsToPixels;
      const toolZ = centerZ + THREE.MathUtils.clamp(harrow.position.z, -halfWorldDepth, halfWorldDepth) * unitsToPixels;
      detachedToolPoint = { x: toolX, y: toolZ };
      context.save();
      context.translate(toolX, toolZ);
      context.fillStyle = '#cf3936';
      context.strokeStyle = '#fff4dc';
      context.lineWidth = 1.7;
      context.beginPath();
      context.moveTo(0, -7);
      context.lineTo(6, 5);
      context.lineTo(-6, 5);
      context.closePath();
      context.fill();
      context.stroke();
      context.restore();
    }

    const x = centerX + THREE.MathUtils.clamp(player.position.x, -halfWorldWidth, halfWorldWidth) * unitsToPixels;
    const y = centerZ + THREE.MathUtils.clamp(player.position.z, -halfWorldDepth, halfWorldDepth) * unitsToPixels;
    const heading = player.inVehicle ? tractor.root.rotation.y : player.heading;
    context.save();
    context.translate(x, y);
    context.rotate(-heading);
    context.shadowColor = 'rgba(26, 48, 41, .4)';
    context.shadowBlur = 5;
    context.fillStyle = player.inVehicle ? '#d8f3d0' : '#fff9e8';
    context.strokeStyle = '#314937';
    context.lineWidth = 2;
    context.beginPath();
    context.moveTo(0, -8);
    context.lineTo(5.8, 5.5);
    context.lineTo(0, 3.2);
    context.lineTo(-5.8, 5.5);
    context.closePath();
    context.fill();
    context.stroke();
    context.restore();
    context.restore();

    if (detachedToolPoint) {
      const markerDistance = Math.hypot(detachedToolPoint.x - x, detachedToolPoint.y - y);
      if (markerDistance < 12) {
        const labelX = Math.min(mapLeft + mapWidth - 30, Math.max(mapLeft + 5, x + 15));
        const labelY = Math.max(mapTop + 10, Math.min(mapTop + mapHeight - 5, y - 12));
        context.strokeStyle = '#cf3936';
        context.lineWidth = 1.4;
        context.beginPath();
        context.moveTo(x + 2, y + 1);
        context.lineTo(labelX - 2, labelY + 1);
        context.stroke();
        context.fillStyle = '#fff8e7';
        context.strokeStyle = '#c5493c';
        context.lineWidth = 1;
        context.fillRect(labelX - 2, labelY - 7, 28, 13);
        context.strokeRect(labelX - 2, labelY - 7, 28, 13);
        context.fillStyle = '#ad3832';
        context.font = '700 7px sans-serif';
        context.fillText('EGGE', labelX, labelY + 2);
      }
    }

    context.strokeStyle = 'rgba(47, 67, 46, .7)';
    context.lineWidth = 1.5;
    context.strokeRect(mapLeft, mapTop, mapWidth, mapHeight);
    const altitude = elevationAtMeters(player.position.x, player.position.z);
    mapPosition.textContent = `X ${formatCoordinate(player.position.x)} · Z ${formatCoordinate(player.position.z)} · H ${altitude.toFixed(0)} m`;
    mapMode.textContent = player.inVehicle ? 'TRAKTOR' : 'ZU FUSS';
    const compassDirections = ['Norden', 'Nordosten', 'Osten', 'Südosten', 'Süden', 'Südwesten', 'Westen', 'Nordwesten'];
    const headingIndex = (Math.round(-heading / (Math.PI / 4)) + 8) % 8;
    minimapCanvas.setAttribute('aria-label', `Geländekarte ${WORLD.label}. Position ${mapPosition.textContent}. Blickrichtung ${compassDirections[headingIndex]}.`);
  }
  const clock = new THREE.Clock();
  let gameStarted = false;
  let elapsed = 0;
  let pointerDragging = false;
  let pointerX = 0;
  let pointerY = 0;

  function resize() {
    const width = window.innerWidth;
    const height = window.innerHeight;
    renderer.setSize(width, height, false);
    camera.aspect = width / Math.max(height, 1);
    camera.updateProjectionMatrix();
  }

  function jump() {
    if (gameStarted && !player.inVehicle && player.onGround) {
      player.jumpSpeed = 4.8;
      player.onGround = false;
    }
  }

  function toggleVehicle() {
    if (!player.inVehicle) {
      const dx = player.position.x - tractor.root.position.x;
      const dz = player.position.z - tractor.root.position.z;
      if (Math.hypot(dx, dz) > 3.65) return;
      player.inVehicle = true;
      player.onGround = true;
      player.jumpSpeed = 0;
      keys.clear();
      tractorControls.speed = 0;
      tractorControls.steering = 0;
      cameraOrbit.yaw = tractor.root.rotation.y + .78;
      cameraOrbit.distance = 24;
      travelMode.textContent = 'AM STEUER';
      tractorDashboard.hidden = false;
      return;
    }

    if (tractorControls.engineRunning) {
      enginePrompt.textContent = 'ENTER · Erst den Motor stoppen';
      return;
    }
    if (Math.abs(tractorControls.speed) > .55) return;
    const stepOut = tractor.root.localToWorld(new THREE.Vector3(-1.7, 0, .35));
    player.position.set(stepOut.x, terrainHeightAt(stepOut.x, stepOut.z), stepOut.z);
    player.heading = tractor.root.rotation.y;
    player.inVehicle = false;
    player.velocityX = 0;
    player.velocityZ = 0;
    keys.clear();
    cameraOrbit.yaw = player.heading;
    cameraOrbit.distance = 42;
    travelMode.textContent = 'ZU FUSS UNTERWEGS';
    tractorDashboard.hidden = true;
  }

  function updateInteractionHint() {
    if (!gameStarted) {
      interactionHint.hidden = true;
      return;
    }
    if (player.inVehicle) {
      if (!tractorControls.engineRunning) {
        interactionHint.textContent = harrow.attached
          ? harrow.lowered
            ? 'ENTER · Motor starten   ·   V · Egge heben   ·   Q · abhängen'
            : 'ENTER · Motor starten   ·   V · Egge senken   ·   Q · abhängen'
          : 'ENTER · Motor starten   ·   Q · Egge ankuppeln';
        interactionHint.hidden = false;
        return;
      }
      if (harrow.attached) {
        interactionHint.textContent = harrow.workEnabled && tractorControls.speed > .35
          ? 'Egge arbeitet · Der Boden wird braun · V hebt die Egge an'
          : harrow.lowered
            ? 'V · Egge heben   ·   Q · Egge abhängen'
          : 'V · Egge senken   ·   Q · Egge abhängen';
      } else {
        const distance = Math.hypot(tractor.root.position.x - harrow.position.x, tractor.root.position.z - harrow.position.z);
        interactionHint.textContent = distance < 5.8
          ? 'Q · Egge ankuppeln'
          : 'Egge: ' + formatCoordinate(distance) + ' m entfernt · langsam rückwärtsfahren (rote Markierung links)';
      }
      interactionHint.hidden = false;
      return;
    }
    const distance = Math.hypot(player.position.x - tractor.root.position.x, player.position.z - tractor.root.position.z);
    const implementDistance = Math.hypot(player.position.x - harrow.position.x, player.position.z - harrow.position.z);
    interactionHint.textContent = distance < 3.65
      ? 'E · In den Traktor einsteigen'
      : 'Der Traktor kann die Scheibenegge mit Q ankuppeln';
    interactionHint.hidden = Math.min(distance, implementDistance) > 4.2;
  }

  function terrainPalette(normalized, target) {
    const lowland = new THREE.Color('#aaa984');
    const meadow = new THREE.Color('#78965c');
    const upland = new THREE.Color('#8b805b');
    const rock = new THREE.Color('#99948a');
    const peak = new THREE.Color('#e1dccd');
    if (normalized < .35) target.copy(lowland).lerp(meadow, normalized / .35);
    else if (normalized < .70) target.copy(meadow).lerp(upland, (normalized - .35) / .35);
    else if (normalized < .90) target.copy(upland).lerp(rock, (normalized - .70) / .20);
    else target.copy(rock).lerp(peak, (normalized - .90) / .10);
    return target;
  }

  function linearToSrgb(value) {
    return Math.round(255 * (value <= .0031308 ? value * 12.92 : 1.055 * Math.pow(value, 1 / 2.4) - .055));
  }

  function liftInstances(instances) {
    const transform = new THREE.Matrix4();
    for (const mesh of instances) {
      for (let index = 0; index < mesh.count; index++) {
        mesh.getMatrixAt(index, transform);
        const matrix = transform.elements;
        matrix[13] += terrainHeightAt(matrix[12], matrix[14]);
        mesh.setMatrixAt(index, transform);
      }
      mesh.instanceMatrix.needsUpdate = true;
    }
  }

  function installHeightmap(image) {
    if (image.naturalWidth !== WORLD.sourceWidth || image.naturalHeight !== WORLD.sourceHeight) {
      throw new Error(`Die Höhenkarte hat nicht die erwarteten Maße ${WORLD.sourceWidth} × ${WORLD.sourceHeight} px.`);
    }

    const imageCanvas = document.createElement('canvas');
    imageCanvas.width = image.naturalWidth;
    imageCanvas.height = image.naturalHeight;
    const imageContext = imageCanvas.getContext('2d', { willReadFrequently: true });
    imageContext.drawImage(image, 0, 0);
    const sourcePixels = imageContext.getImageData(0, 0, imageCanvas.width, imageCanvas.height).data;
    const segmentsX = terrainSegmentsX;
    const segmentsZ = terrainSegmentsZ;
    const fieldWidth = segmentsX + 1;
    const fieldHeight = segmentsZ + 1;
    terrainSamples = new Uint8Array(fieldWidth * fieldHeight);
    elevationMapResolution = { width: fieldWidth, height: fieldHeight };

    const geometry = new THREE.PlaneGeometry(WORLD.widthMeters, WORLD.depthMeters, segmentsX, segmentsZ);
    const positions = geometry.attributes.position;
    const colors = new Float32Array(positions.count * 3);
    const medianWindow = new Uint8Array(25);
    const vertexColor = new THREE.Color();
    let windowIndex = 0;

    for (let row = 0; row < fieldHeight; row++) {
      const sourceY = Math.round((row / segmentsZ) * (image.naturalHeight - 1));
      for (let column = 0; column < fieldWidth; column++) {
        const sourceX = Math.round((column / segmentsX) * (image.naturalWidth - 1));
        let sampleIndex = 0;
        for (let offsetY = -2; offsetY <= 2; offsetY++) {
          const pixelY = THREE.MathUtils.clamp(sourceY + offsetY, 0, image.naturalHeight - 1);
          for (let offsetX = -2; offsetX <= 2; offsetX++) {
            const pixelX = THREE.MathUtils.clamp(sourceX + offsetX, 0, image.naturalWidth - 1);
            medianWindow[sampleIndex++] = sourcePixels[(pixelY * image.naturalWidth + pixelX) * 4];
          }
        }
        medianWindow.sort();
        const elevationValue = medianWindow[12];
        const index = row * fieldWidth + column;
        terrainSamples[index] = elevationValue;
        const elevation = WORLD.minimumElevationMeters + elevationValue / 255 * (WORLD.maximumElevationMeters - WORLD.minimumElevationMeters);
        const y = elevation - WORLD.minimumElevationMeters;
        positions.setZ(index, y);
        terrainPalette(elevationValue / 255, vertexColor);
        colors[index * 3] = vertexColor.r;
        colors[index * 3 + 1] = vertexColor.g;
        colors[index * 3 + 2] = vertexColor.b;
        windowIndex = index;
      }
    }

    if (windowIndex !== positions.count - 1) throw new Error('Die Höhenkarte konnte nicht vollständig gelesen werden.');
    geometry.setAttribute('color', new THREE.BufferAttribute(colors, 3));
    geometry.attributes.position.needsUpdate = true;
    geometry.computeVertexNormals();
    geometry.computeBoundingBox();
    geometry.computeBoundingSphere();
    const previousGeometry = ground.geometry;
    ground.geometry = geometry;
    previousGeometry.dispose();
    const mapInset = 12;
    const mapWidth = minimapCanvas.width - mapInset * 2;
    const mapHeight = Math.round(mapWidth * WORLD.depthMeters / WORLD.widthMeters);
    topographyMapImage = minimapContext.createImageData(mapWidth, mapHeight);
    const topographicColor = new THREE.Color();
    for (let y = 0; y < mapHeight; y++) {
      const sourceRow = Math.round((y / (mapHeight - 1)) * (fieldHeight - 1));
      for (let x = 0; x < mapWidth; x++) {
        const sourceColumn = Math.round((x / (mapWidth - 1)) * (fieldWidth - 1));
        const shade = terrainSamples[sourceRow * fieldWidth + sourceColumn];
        terrainPalette(shade / 255, topographicColor);
        const index = (y * mapWidth + x) * 4;
        topographyMapImage.data[index] = linearToSrgb(topographicColor.r);
        topographyMapImage.data[index + 1] = linearToSrgb(topographicColor.g);
        topographyMapImage.data[index + 2] = linearToSrgb(topographicColor.b);
        topographyMapImage.data[index + 3] = 255;
      }
    }

    liftInstances([...grassPatches, treeTrunks, ...treeCrowns, pineTrunk, ...pineCrowns, stones]);
    const mountainTransform = new THREE.Matrix4();
    for (let index = 0; index < mountains.count; index++) {
      mountains.getMatrixAt(index, mountainTransform);
      mountainTransform.elements[13] += terrainHeightAt(mountainTransform.elements[12], mountainTransform.elements[14]);
      mountains.setMatrixAt(index, mountainTransform);
    }
    mountains.instanceMatrix.needsUpdate = true;

    player.position.y = terrainHeightAt(player.position.x, player.position.z);
    avatar.position.copy(player.position);
    shadow.position.y = player.position.y + .013;
    tractor.root.position.y = terrainHeightAt(tractor.root.position.x, tractor.root.position.z);
    harrow.root.position.y = terrainHeightAt(harrow.root.position.x, harrow.root.position.z) + harrow.lift;
    tractor.root.updateMatrixWorld(true);
    harrow.root.updateMatrixWorld(true);
    window.__inspectParkedHarrow = () => {
      scene.updateMatrixWorld(true);
      camera.updateMatrixWorld(true);
      const bounds = new THREE.Box3().setFromObject(harrow.root);
      const project = point => {
        point.project(camera);
        return [point.x, point.y, point.z];
      };
      const corners = [];
      for (const x of [bounds.min.x, bounds.max.x]) for (const y of [bounds.min.y, bounds.max.y]) for (const z of [bounds.min.z, bounds.max.z]) corners.push(project(new THREE.Vector3(x, y, z)));
      return JSON.stringify({ position: harrow.root.position.toArray(), visible: harrow.root.visible, attached: harrow.attached, lowered: harrow.lowered, children: harrow.root.children.length, bounds: [bounds.min.toArray(), bounds.max.toArray()], corners, camera: camera.position.toArray(), calls: renderer.info.render.calls });
    };
    const cameraDistance = cameraOrbit.distance;
    const cameraHorizontalDistance = cameraDistance * Math.cos(cameraOrbit.pitch);
    camera.position.set(
      player.position.x + Math.sin(cameraOrbit.yaw) * cameraHorizontalDistance,
      player.position.y + 1.1 + cameraDistance * Math.sin(cameraOrbit.pitch),
      player.position.z + Math.cos(cameraOrbit.yaw) * cameraHorizontalDistance
    );
    camera.lookAt(player.position.x, player.position.y + 1, player.position.z);
    elevationRange.textContent = `${WORLD.minimumElevationMeters}–${Math.ceil(WORLD.maximumElevationMeters)} m`;
    const position = mapPosition.textContent;
    mapPosition.setAttribute('aria-label', `Koordinaten und Höhe: ${position}`);
    minimapCanvas.setAttribute('aria-label', `Geländekarte, ${WORLD.label}; Höhen ${WORLD.minimumElevationMeters} bis ${WORLD.maximumElevationMeters} Meter.`);
  }

  heightmapLoad.then(image => {
    installHeightmap(image);
    startDescription.textContent = 'Erkunde eine echte, maßstabsgetreue Landschaft. Das Höhenrelief folgt den Geländedaten aus deiner Karte.';
    startButton.disabled = false;
    startButton.innerHTML = 'Welt betreten <span aria-hidden="true">→</span>';
    drawMinimap();
  }).catch(error => {
    errorMessage.hidden = false;
    errorMessage.textContent = `${error.message} Bitte lade die Höhenkarte erneut in den Projektordner hoch.`;
    startButton.textContent = 'Höhenkarte konnte nicht geladen werden';
    startButton.disabled = true;
  });

  window.addEventListener('resize', resize);
  resize();

  startButton.addEventListener('click', () => {
    gameStarted = true;
    welcome.classList.add('hidden');
    hud.hidden = false;
    minimapPanel.hidden = false;
    if (!worldAudio.muted) worldAudio.start();
    canvas.focus({ preventScroll: true });
    cameraOrbit.yaw = 0;
    cameraOrbit.distance = 42;
  });

  helpButton.addEventListener('click', () => {
    if (player.inVehicle) {
      tractorControls.speed = 0;
      tractorControls.engineRunning = false;
      persistEngineHours();
      toggleVehicle();
    }
    gameStarted = false;
    keys.clear();
    hud.hidden = true;
    minimapPanel.hidden = true;
    tractorDashboard.hidden = true;
    interactionHint.hidden = true;
    welcome.classList.remove('hidden');
  });

  audioToggle.disabled = !worldAudio.supported;
  if (!worldAudio.supported) {
    audioToggle.setAttribute('aria-label', 'Naturgeräusche werden von diesem Browser nicht unterstützt');
    audioToggle.title = 'Dein Browser unterstützt keine Naturgeräusche';
  }
  audioToggle.addEventListener('click', () => {
    const muted = worldAudio.setMuted(!worldAudio.muted);
    audioToggle.setAttribute('aria-pressed', String(!muted));
    audioToggle.setAttribute('aria-label', muted ? 'Naturgeräusche einschalten' : 'Naturgeräusche ausschalten');
    audioToggle.title = muted ? 'Naturgeräusche einschalten' : 'Naturgeräusche ausschalten';
    audioToggle.textContent = muted ? '♪' : '♬';
  });

  window.addEventListener('keydown', event => {
    if (['Space', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(event.code)) event.preventDefault();
    if (!event.repeat && event.code === 'KeyE' && gameStarted) toggleVehicle();
    if (!event.repeat && event.code === 'Enter' && gameStarted && player.inVehicle) {
      if (!tractorControls.engineRunning) {
        tractorControls.engineRunning = true;
        tractorControls.timeSinceHourSave = 0;
        tractorControls.engineStartSeconds = 0;
        tractorControls.engineRpm = 1000;
        updateDashboard(0);
      } else if (Math.abs(tractorControls.speed) <= .25) {
        tractorControls.speed = 0;
        tractorControls.engineRunning = false;
        tractorControls.engineRpm = 0;
        tractorControls.timeSinceHourSave = 0;
        persistEngineHours();
        updateDashboard(0);
      } else {
        enginePrompt.textContent = 'Zum Stoppen bitte erst anhalten';
      }
    }
    if (!event.repeat && event.code === 'KeyQ' && gameStarted && player.inVehicle) {
      if (harrow.attached) {
        harrow.detach();
        worldAudio.click(false);
      } else {
        const distance = Math.hypot(tractor.root.position.x - harrow.position.x, tractor.root.position.z - harrow.position.z);
        if (Math.abs(tractorControls.speed) > 1.05) {
          interactionHint.textContent = 'Zum Ankuppeln bitte erst anhalten';
        } else if (distance <= 5.8) {
          harrow.attach();
          worldAudio.click(true);
        } else {
          interactionHint.textContent = 'Egge: ' + formatCoordinate(distance) + ' m · langsam rückwärtsfahren';
        }
      }
    }
    if (!event.repeat && event.code === 'KeyV' && gameStarted && player.inVehicle && harrow.attached) {
      harrow.toggleLowered();
    }
    if (!event.repeat && event.code === 'Space') {
      if (!gameStarted) startButton.click();
      else if (player.inVehicle && tractorControls.engineRunning) {
        tractorControls.direction *= -1;
        updateDashboard(0);
      } else if (!player.inVehicle) jump();
      else enginePrompt.textContent = 'ENTER · Motor starten, dann Richtung wechseln';
    }
    if (!event.repeat && event.code === 'Enter' && !gameStarted && document.activeElement !== helpButton) startButton.click();
    keys.add(event.code);
  });

  window.addEventListener('keyup', event => keys.delete(event.code));
  window.addEventListener('blur', () => keys.clear());

  canvas.addEventListener('pointerdown', event => {
    if (event.button !== 0) return;
    pointerDragging = true;
    pointerX = event.clientX;
    pointerY = event.clientY;
    canvas.classList.add('dragging');
    canvas.setPointerCapture(event.pointerId);
  });

  canvas.addEventListener('pointermove', event => {
    if (!pointerDragging) return;
    cameraOrbit.yaw -= (event.clientX - pointerX) * .0055;
    cameraOrbit.pitch = THREE.MathUtils.clamp(cameraOrbit.pitch + (event.clientY - pointerY) * .0038, .1, 1.05);
    pointerX = event.clientX;
    pointerY = event.clientY;
  });

  function finishDrag() {
    pointerDragging = false;
    canvas.classList.remove('dragging');
  }
  canvas.addEventListener('pointerup', finishDrag);
  canvas.addEventListener('pointercancel', finishDrag);
  canvas.addEventListener('lostpointercapture', finishDrag);
  canvas.addEventListener('contextmenu', event => event.preventDefault());
  canvas.addEventListener('wheel', event => {
    event.preventDefault();
    cameraOrbit.distance = THREE.MathUtils.clamp(cameraOrbit.distance + event.deltaY * .05, 18, 220);
  }, { passive: false });

  function updatePlayer(delta) {
    if (player.inVehicle) {
      const steering = Number(keys.has('KeyD') || keys.has('ArrowRight')) - Number(keys.has('KeyA') || keys.has('ArrowLeft'));
      const accelerate = keys.has('KeyW') || keys.has('ArrowUp');
      const brake = keys.has('KeyS') || keys.has('ArrowDown');
      if (!tractorControls.engineRunning) {
        tractorControls.speed *= Math.exp(-4 * delta);
      } else if (accelerate) {
        const speedOpposesGear = Math.abs(tractorControls.speed) > .05
          && Math.sign(tractorControls.speed) !== tractorControls.direction;
        if (speedOpposesGear) {
          const remainingSpeed = Math.max(0, Math.abs(tractorControls.speed) - 7 * delta);
          tractorControls.speed = Math.sign(tractorControls.speed) * remainingSpeed;
        } else {
          tractorControls.speed = THREE.MathUtils.clamp(
            tractorControls.speed + tractorControls.direction * 4.2 * delta,
            -MAX_TRACTOR_SPEED,
            MAX_TRACTOR_SPEED
          );
        }
      } else if (brake) {
        const reducedSpeed = Math.max(0, Math.abs(tractorControls.speed) - 12 * delta);
        tractorControls.speed = Math.sign(tractorControls.speed) * reducedSpeed;
      } else {
        tractorControls.speed *= Math.exp(-.25 * delta);
      }
      if (Math.abs(tractorControls.speed) < .035) tractorControls.speed = 0;
      tractorControls.steering += (steering - tractorControls.steering) * (1 - Math.exp(-8 * delta));
      const turnStrength = Math.min(Math.abs(tractorControls.speed) / 1.7, 1);
      tractor.root.rotation.y -= tractorControls.steering * turnStrength * Math.sign(tractorControls.speed) * .82 * delta;
      tractor.root.position.x -= Math.sin(tractor.root.rotation.y) * tractorControls.speed * delta;
      tractor.root.position.z -= Math.cos(tractor.root.rotation.y) * tractorControls.speed * delta;
      tractor.root.position.x = THREE.MathUtils.clamp(tractor.root.position.x, -halfWorldWidth + 5, halfWorldWidth - 5);
      tractor.root.position.z = THREE.MathUtils.clamp(tractor.root.position.z, -halfWorldDepth + 5, halfWorldDepth - 5);
      tractor.root.position.y = terrainHeightAt(tractor.root.position.x, tractor.root.position.z);
      tractor.rotateWheels(tractorControls.speed * delta);
      tractor.steer(-tractorControls.steering * .42);
      player.position.copy(tractor.root.position);
      player.position.y = tractor.root.position.y;
      player.heading = tractor.root.rotation.y;
      player.walking = false;
    } else if (gameStarted) {
      const forwardInput = Number(keys.has('KeyW') || keys.has('ArrowUp')) - Number(keys.has('KeyS') || keys.has('ArrowDown'));
      const rightInput = Number(keys.has('KeyD') || keys.has('ArrowRight')) - Number(keys.has('KeyA') || keys.has('ArrowLeft'));
      const magnitude = Math.hypot(forwardInput, rightInput);
      let targetX = 0;
      let targetZ = 0;
      if (magnitude > 0) {
        const localForward = forwardInput / magnitude;
        const localRight = rightInput / magnitude;
        targetX = -Math.sin(cameraOrbit.yaw) * localForward + Math.cos(cameraOrbit.yaw) * localRight;
        targetZ = -Math.cos(cameraOrbit.yaw) * localForward - Math.sin(cameraOrbit.yaw) * localRight;
        player.heading = Math.atan2(-targetX, -targetZ);
      }

      const response = magnitude > 0 ? 11 : 8;
      const blend = 1 - Math.exp(-response * delta);
      player.velocityX += (targetX * 2.2 - player.velocityX) * blend;
      player.velocityZ += (targetZ * 2.2 - player.velocityZ) * blend;
      player.position.x += player.velocityX * delta;
      player.position.z += player.velocityZ * delta;
      player.position.x = THREE.MathUtils.clamp(player.position.x, -halfWorldWidth + .7, halfWorldWidth - .7);
      player.position.z = THREE.MathUtils.clamp(player.position.z, -halfWorldDepth + .7, halfWorldDepth - .7);
      player.walking = magnitude > 0;
      const groundHeight = terrainHeightAt(player.position.x, player.position.z);

      if (!player.onGround) {
        player.jumpSpeed -= 9.81 * delta;
        player.position.y += player.jumpSpeed * delta;
        if (player.position.y <= groundHeight) {
          player.position.y = groundHeight;
          player.jumpSpeed = 0;
          player.onGround = true;
        }
      } else {
        player.position.y = groundHeight;
      }
    }

    if (!player.inVehicle) avatar.position.copy(player.position);
    else avatar.position.copy(tractor.root.localToWorld(new THREE.Vector3(0, .34, .83)));
    avatar.rotation.y = tractor.root.rotation.y;
    character.rotation.y = player.inVehicle ? 0 : player.heading;
    for (const leg of legPivots) leg.visible = !player.inVehicle;
    const stride = player.walking && player.onGround ? Math.sin(elapsed * 9.5) * .5 : 0;
    legPivots[0].rotation.x = stride;
    legPivots[1].rotation.x = -stride;
    armPivots[0].rotation.x = player.inVehicle ? 1.12 : -stride * .62;
    armPivots[1].rotation.x = player.inVehicle ? 1.12 : stride * .62;
    character.position.y = player.onGround && player.walking ? Math.abs(Math.sin(elapsed * 19)) * .025 : 0;

    shadow.visible = !player.inVehicle;
    shadow.position.x = player.position.x;
    shadow.position.y = player.position.y + .013;
    shadow.position.z = player.position.z;
    const shadowScale = 1 + Math.min(player.position.y * .09, .2);
    shadow.scale.set(shadowScale, shadowScale, 1);
    shadow.material.opacity = Math.max(.35 - player.position.y * .1, .12);
    harrow.update(delta, player.inVehicle ? tractorControls.speed : 0);
    updateInteractionHint();
  }

  function updateCamera(delta) {
    const cameraTarget = new THREE.Vector3(player.position.x, player.position.y + 1.1, player.position.z);
    const horizontalDistance = cameraOrbit.distance * Math.cos(cameraOrbit.pitch);
    const cameraPosition = new THREE.Vector3(
      cameraTarget.x + Math.sin(cameraOrbit.yaw) * horizontalDistance,
      cameraTarget.y + cameraOrbit.distance * Math.sin(cameraOrbit.pitch),
      cameraTarget.z + Math.cos(cameraOrbit.yaw) * horizontalDistance
    );
    cameraPosition.y = Math.max(cameraPosition.y, terrainHeightAt(cameraPosition.x, cameraPosition.z) + 2.5);
    const smoothing = 1 - Math.exp(-6 * delta);
    camera.position.lerp(cameraPosition, smoothing);
    cameraOrbit.target.lerp(cameraTarget, smoothing);
    camera.lookAt(cameraOrbit.target);
  }

  function animate() {
    requestAnimationFrame(animate);
    const delta = Math.min(clock.getDelta(), .04);
    elapsed += delta;
    updatePlayer(delta);
    updateCamera(delta);
    if (elapsed - lastMinimapRender >= .14) {
      drawMinimap();
      lastMinimapRender = elapsed;
    }
    updateDashboard(delta);
    renderer.render(scene, camera);
  }

  camera.position.set(0, 5, cameraOrbit.distance);
  camera.lookAt(0, 1, 0);
  animate();
}

'use strict';

const canvas = document.querySelector('#world');
const welcome = document.querySelector('#welcome');
const startButton = document.querySelector('#start-button');
const helpButton = document.querySelector('#help-button');
const hud = document.querySelector('#hud');
const travelMode = document.querySelector('#travel-mode');
const interactionHint = document.querySelector('#interaction-hint');
const errorMessage = document.querySelector('#error-message');

  if (!window.THREE || !window.createTractor || !window.createDiscHarrow) {
  errorMessage.hidden = false;
} else {
  const THREE = window.THREE;
  const scene = new THREE.Scene();
  const skyColor = new THREE.Color('#bbddea');
  scene.background = skyColor;
  scene.fog = new THREE.Fog(skyColor, 90, 300);

  const camera = new THREE.PerspectiveCamera(55, 1, .1, 650);
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: false });
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 1.75));
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = 1.12;

  scene.add(new THREE.HemisphereLight('#f4fcff', '#6c8051', 2.2));
  const sun = new THREE.DirectionalLight('#fff3d7', 2.1);
  sun.position.set(-50, 75, 35);
  scene.add(sun);

  const ground = new THREE.Mesh(
    new THREE.PlaneGeometry(12000, 12000),
    new THREE.MeshStandardMaterial({ color: '#749e4b', roughness: 1 })
  );
  ground.rotation.x = -Math.PI / 2;
  ground.position.y = -.045;
  scene.add(ground);

  const horizon = new THREE.Mesh(
    new THREE.SphereGeometry(360, 40, 20),
    new THREE.MeshBasicMaterial({ color: '#c7e5eb', side: THREE.BackSide })
  );
  horizon.position.y = 5;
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
  grassGeometries.forEach(geometry => {
    grassMaterials.forEach((material, materialIndex) => {
      const count = materialIndex === 0 ? 1000 : 650;
      const tuft = new THREE.InstancedMesh(geometry, material, count);
      const transform = new THREE.Object3D();
      for (let index = 0; index < count; index++) {
        transform.position.set((Math.random() - .5) * 470, .13, (Math.random() - .5) * 470);
        transform.rotation.set(0, Math.random() * Math.PI, (Math.random() - .5) * .24);
        const scale = .55 + Math.random() * .85;
        transform.scale.set(scale, scale, scale);
        transform.updateMatrix();
        tuft.setMatrixAt(index, transform.matrix);
      }
      scene.add(tuft);
    });
  });

  const trunkGeometry = new THREE.CylinderGeometry(.17, .27, 2.2, 6);
  const trunkMaterial = new THREE.MeshStandardMaterial({ color: '#856549', roughness: 1 });
  const leafMaterials = [
    new THREE.MeshStandardMaterial({ color: '#778f58', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#93a866', roughness: 1 }),
    new THREE.MeshStandardMaterial({ color: '#819c60', roughness: 1 })
  ];
  const treeCount = 42;
  const treeTrunks = new THREE.InstancedMesh(trunkGeometry, trunkMaterial, treeCount);
  const crownGeometry = new THREE.IcosahedronGeometry(1, 1);
  const treeCrowns = [0, 1].map(() => new THREE.InstancedMesh(crownGeometry, leafMaterials[1], treeCount));
  const treeTransform = new THREE.Object3D();
  const crownOffsets = [
    { position: new THREE.Vector3(0, 2.65, 0), scale: new THREE.Vector3(1.12, 1.17, .95) },
    { position: new THREE.Vector3(.36, 2.22, .2), scale: new THREE.Vector3(.72, .77, .74) }
  ];
  function makeTree(x, z, scale = .75 + Math.random() * .8) {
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
  for (let index = 0; index < 42; index++) {
    const angle = Math.random() * Math.PI * 2;
    const distance = 44 + Math.random() * 190;
    makeTree(Math.cos(angle) * distance, Math.sin(angle) * distance);
  }

  const stoneMaterial = new THREE.MeshStandardMaterial({ color: '#a89b7c', roughness: 1 });
  const stoneGeometry = new THREE.DodecahedronGeometry(1, 0);
  for (let index = 0; index < 34; index++) {
    const angle = Math.random() * Math.PI * 2;
    const distance = 18 + Math.random() * 205;
    const stone = new THREE.Mesh(stoneGeometry, stoneMaterial);
    const scale = .32 + Math.random() * .9;
    stone.position.set(Math.cos(angle) * distance, scale * .55, Math.sin(angle) * distance);
    stone.scale.set(scale * 1.2, scale * .85, scale);
    stone.rotation.set(Math.random() * .6, Math.random() * Math.PI, Math.random() * .6);
    scene.add(stone);
  }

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
  const harrow = window.createDiscHarrow(THREE, scene, tractor);
  const player = {
    position: new THREE.Vector3(0, 0, 0),
    velocityX: 0,
    velocityZ: 0,
    jumpSpeed: 0,
    onGround: true,
    walking: false,
    heading: 0,
    inVehicle: false
  };
  avatar.scale.setScalar(.8);
  avatar.position.copy(player.position);

  const keys = new Set();
  const cameraOrbit = { yaw: 0, pitch: .31, distance: 12, target: new THREE.Vector3(0, 0, 0) };
  const tractorControls = { speed: 0, steering: 0 };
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
      player.jumpSpeed = 8.7;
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
      cameraOrbit.yaw = tractor.root.rotation.y + .18;
      cameraOrbit.distance = 10;
      travelMode.textContent = 'AM STEUER';
      return;
    }

    if (Math.abs(tractorControls.speed) > .55) return;
    const stepOut = tractor.root.localToWorld(new THREE.Vector3(-1.7, 0, .35));
    player.position.set(stepOut.x, 0, stepOut.z);
    player.heading = tractor.root.rotation.y;
    player.inVehicle = false;
    player.velocityX = 0;
    player.velocityZ = 0;
    keys.clear();
    cameraOrbit.yaw = player.heading;
    cameraOrbit.distance = 12;
    travelMode.textContent = 'ZU FUSS UNTERWEGS';
  }

  function updateInteractionHint() {
    interactionHint.dataset.implementAttached = String(harrow.attached);
    interactionHint.dataset.implementLowered = String(harrow.lowered);
    interactionHint.dataset.tilledTiles = String(harrow.tilledTileCount);
    interactionHint.dataset.toolWorking = String(harrow.workEnabled && tractorControls.speed > .35);
    interactionHint.dataset.tractorSpeed = tractorControls.speed.toFixed(2);
    interactionHint.dataset.implementLift = harrow.lift.toFixed(3);
    if (!gameStarted) {
      interactionHint.hidden = true;
      return;
    }
    if (player.inVehicle) {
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
          : 'Langsam rückwärts zur Egge fahren';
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

  window.addEventListener('resize', resize);
  resize();

  startButton.addEventListener('click', () => {
    gameStarted = true;
    welcome.classList.add('hidden');
    hud.hidden = false;
    canvas.focus({ preventScroll: true });
    cameraOrbit.yaw = 0;
    cameraOrbit.distance = 12;
  });

  helpButton.addEventListener('click', () => {
    if (player.inVehicle) {
      tractorControls.speed = 0;
      toggleVehicle();
    }
    gameStarted = false;
    keys.clear();
    hud.hidden = true;
    interactionHint.hidden = true;
    welcome.classList.remove('hidden');
  });

  window.addEventListener('keydown', event => {
    if (['Space', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(event.code)) event.preventDefault();
    if (!event.repeat && event.code === 'KeyE' && gameStarted) toggleVehicle();
    if (!event.repeat && event.code === 'KeyQ' && gameStarted && player.inVehicle) {
      if (harrow.attached) {
        harrow.detach();
      } else {
        const distance = Math.hypot(tractor.root.position.x - harrow.position.x, tractor.root.position.z - harrow.position.z);
        if (Math.abs(tractorControls.speed) > 1.05) {
          interactionHint.textContent = 'Zum Ankuppeln bitte erst anhalten';
        } else if (distance <= 5.8) {
          harrow.attach();
        } else {
          interactionHint.textContent = 'Langsam rückwärts zur Egge fahren';
        }
      }
    }
    if (!event.repeat && event.code === 'KeyV' && gameStarted && player.inVehicle && harrow.attached) {
      harrow.toggleLowered();
    }
    if (!event.repeat && event.code === 'Space') {
      if (!gameStarted) startButton.click();
      else if (!player.inVehicle) jump();
    }
    if (event.code === 'Enter' && !gameStarted && document.activeElement !== helpButton) startButton.click();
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
    cameraOrbit.distance = THREE.MathUtils.clamp(cameraOrbit.distance + event.deltaY * .012, 6, 24);
  }, { passive: false });

  function updatePlayer(delta) {
    if (player.inVehicle) {
      const throttle = Number(keys.has('KeyW') || keys.has('ArrowUp')) - Number(keys.has('KeyS') || keys.has('ArrowDown'));
      const steering = Number(keys.has('KeyD') || keys.has('ArrowRight')) - Number(keys.has('KeyA') || keys.has('ArrowLeft'));
      if (throttle) tractorControls.speed = THREE.MathUtils.clamp(tractorControls.speed + throttle * 16 * delta, -3.6, 8);
      else tractorControls.speed *= Math.exp(-1.15 * delta);
      if (Math.abs(tractorControls.speed) < .035) tractorControls.speed = 0;
      tractorControls.steering += (steering - tractorControls.steering) * (1 - Math.exp(-8 * delta));
      const turnStrength = Math.min(Math.abs(tractorControls.speed) / 1.7, 1);
      tractor.root.rotation.y -= tractorControls.steering * turnStrength * Math.sign(tractorControls.speed) * .82 * delta;
      tractor.root.position.x -= Math.sin(tractor.root.rotation.y) * tractorControls.speed * delta;
      tractor.root.position.z -= Math.cos(tractor.root.rotation.y) * tractorControls.speed * delta;
      tractor.rotateWheels(tractorControls.speed * delta);
      tractor.steer(-tractorControls.steering * .42);
      player.position.copy(tractor.root.position);
      player.position.y = 0;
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
      player.velocityX += (targetX * 7.2 - player.velocityX) * blend;
      player.velocityZ += (targetZ * 7.2 - player.velocityZ) * blend;
      player.position.x += player.velocityX * delta;
      player.position.z += player.velocityZ * delta;
      player.walking = magnitude > 0;

      if (!player.onGround) {
        player.jumpSpeed -= 21 * delta;
        player.position.y += player.jumpSpeed * delta;
        if (player.position.y <= 0) {
          player.position.y = 0;
          player.jumpSpeed = 0;
          player.onGround = true;
        }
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
    renderer.render(scene, camera);
  }

  camera.position.set(0, 5, 12);
  camera.lookAt(0, 1, 0);
  animate();
}

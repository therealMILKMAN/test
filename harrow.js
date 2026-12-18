'use strict';

window.createDiscHarrow = function createDiscHarrow(THREE, scene, tractor, groundHeightAt = () => 0) {
  const workingWidth = 4.25;
  const root = new THREE.Group();
  const parts = new THREE.Group();
  const headstock = new THREE.Group();
  const roots = new THREE.Group();
  parts.add(headstock, roots);
  root.add(parts);

  const red = new THREE.MeshStandardMaterial({ color: '#c62630', roughness: .68, metalness: .12 });
  const redSide = new THREE.MeshStandardMaterial({ color: '#97272b', roughness: .72, metalness: .12 });
  const blade = new THREE.MeshStandardMaterial({ color: '#a93634', roughness: .66, metalness: .21, side: THREE.DoubleSide });
  const metal = new THREE.MeshStandardMaterial({ color: '#858880', roughness: .49, metalness: .55 });
  const rollerYellow = new THREE.MeshStandardMaterial({ color: '#e4be37', roughness: .63, metalness: .08 });
  const rollerShade = new THREE.MeshStandardMaterial({ color: '#ba9726', roughness: .68, metalness: .09 });
  const smallDark = new THREE.MeshStandardMaterial({ color: '#302d29', roughness: .87 });

  function box(width, height, depth, material, x, y, z, parent = parts) {
    const mesh = new THREE.Mesh(new THREE.BoxGeometry(width, height, depth), material);
    mesh.position.set(x, y, z);
    parent.add(mesh);
    return mesh;
  }

  function bar(start, end, radius, material, parent = parts) {
    const from = new THREE.Vector3(...start);
    const to = new THREE.Vector3(...end);
    const direction = to.clone().sub(from);
    const mesh = new THREE.Mesh(new THREE.CylinderGeometry(radius * .8, radius, direction.length(), 7), material);
    mesh.position.copy(from).add(to).multiplyScalar(.5);
    mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), direction.normalize());
    parent.add(mesh);
    return mesh;
  }

  // Narrow three-point drawbar joins the implement's three pins to the tractor linkage.
  box(.14, .15, .76, redSide, 0, .56, -.42, headstock);
  for (const side of [-1, 1]) {
    bar([side * .07, .59, -.65], [side * .82, .38, .32], .062, red, headstock);
    bar([side * .065, .6, -.65], [side * .78, .57, -.79], .047, redSide, headstock);
    bar([side * .07, .57, -.4], [side * .73, .4, 1.36], .064, redSide, roots);
    bar([side * .07, .57, -.43], [side * 1.92, .62, -.37], .072, red, parts);
    const pin = new THREE.Mesh(new THREE.CylinderGeometry(.105, .105, .16, 12), metal);
    pin.rotation.z = Math.PI / 2;
    pin.position.set(side * .77, .39, .31);
    headstock.add(pin);
  }
  bar([-.77, .62, -.39], [-1.89, .95, -.33], .079, red, parts);
  bar([.77, .62, -.39], [1.89, .95, -.33], .079, red, parts);
  box(3.7, .12, .17, redSide, 0, .79, -.31);
  box(3.75, .115, .17, red, 0, .71, 1.3);

  // Fourteen stylized, angled steel discs, staggered to span the full 4.25 m.
  const discGeometry = new THREE.CircleGeometry(.32, 24);
  const discMeshes = new THREE.InstancedMesh(discGeometry, blade, 14);
  const discHubs = new THREE.InstancedMesh(new THREE.CylinderGeometry(.073, .073, .12, 10), metal, 14);
  const discTransform = new THREE.Object3D();
  const hubTransform = new THREE.Object3D();
  for (let index = 0; index < 14; index++) {
    const x = -1.97 + index * (3.94 / 13);
    const row = index % 2;
    const z = row ? .42 : .1;
    discTransform.position.set(x, .365, z);
    discTransform.rotation.set(0, row ? -.43 : .43, 0);
    discTransform.updateMatrix();
    discMeshes.setMatrixAt(index, discTransform.matrix);
    hubTransform.position.set(x, .365, z);
    hubTransform.rotation.set(Math.PI / 2, 0, 0);
    hubTransform.updateMatrix();
    discHubs.setMatrixAt(index, hubTransform.matrix);
    bar([x, .72, .35], [x, .64, z], .027, metal);
  }
  discMeshes.instanceMatrix.needsUpdate = true;
  discHubs.instanceMatrix.needsUpdate = true;
  parts.add(discMeshes, discHubs);

  box(4.17, .14, .16, red, 0, .72, .26);
  box(4.17, .14, .16, redSide, 0, .72, .58);
  box(4.22, .16, .16, red, 0, .54, 1.29);
  bar([-1.9, .86, .28], [1.9, .86, .28], .032, metal);
  bar([-1.9, .82, 1.32], [1.9, .82, 1.32], .032, metal);

  // Rear press roller: a yellow drum with raised packer rings.
  const roller = new THREE.Group();
  roller.position.set(0, .385, 1.73);
  parts.add(roller);
  const drum = new THREE.Mesh(new THREE.CylinderGeometry(.36, .36, 4.03, 32), rollerYellow);
  drum.rotation.z = Math.PI / 2;
  roller.add(drum);
  const ribMaterial = new THREE.MeshStandardMaterial({ color: '#ffffff', roughness: .64, metalness: .08 });
  const rollerRibs = new THREE.InstancedMesh(new THREE.TorusGeometry(.351, .025, 6, 18), ribMaterial, 27);
  const ribTransform = new THREE.Object3D();
  for (let rib = 0; rib < 27; rib++) {
    ribTransform.position.x = -1.95 + rib * 3.9 / 26;
    ribTransform.rotation.y = Math.PI / 2;
    ribTransform.updateMatrix();
    rollerRibs.setMatrixAt(rib, ribTransform.matrix);
    rollerRibs.setColorAt(rib, rib % 3 ? rollerYellow.color : rollerShade.color);
  }
  rollerRibs.instanceMatrix.needsUpdate = true;
  if (rollerRibs.instanceColor) rollerRibs.instanceColor.needsUpdate = true;
  roller.add(rollerRibs);
  for (const side of [-1, 1]) {
    const endCap = new THREE.Mesh(new THREE.CylinderGeometry(.14, .14, .15, 14), redSide);
    endCap.rotation.z = Math.PI / 2;
    endCap.position.x = side * 2.04;
    roller.add(endCap);
    const bearing = new THREE.Mesh(new THREE.CylinderGeometry(.085, .085, .23, 10), metal);
    bearing.rotation.z = Math.PI / 2;
    bearing.position.set(side * 1.75, .06, -.04);
    parts.add(bearing);
    bar([side * 1.73, .44, 1.32], [side * 1.75, .44, 1.73], .047, redSide);
  }

  const soilCapacity = 1800;
  const soilTileGeometry = new THREE.PlaneGeometry(1, 1);
  const soilBaseMaterial = new THREE.MeshStandardMaterial({ color: '#ffffff', roughness: 1 });
  const furrowMaterial = new THREE.MeshStandardMaterial({ color: '#ffffff', roughness: 1 });
  const clodMaterial = new THREE.MeshStandardMaterial({ color: '#ffffff', roughness: 1 });
  const soilBase = new THREE.InstancedMesh(soilTileGeometry, soilBaseMaterial, soilCapacity);
  const furrowsPerTile = 12;
  const furrows = new THREE.InstancedMesh(soilTileGeometry, furrowMaterial, soilCapacity * furrowsPerTile);
  const clodsPerTile = 3;
  const clods = new THREE.InstancedMesh(soilTileGeometry, clodMaterial, soilCapacity * clodsPerTile);
  soilBase.count = 0;
  furrows.count = 0;
  clods.count = 0;
  for (const mesh of [soilBase, furrows, clods]) {
    mesh.frustumCulled = false;
    mesh.renderOrder = 1;
    scene.add(mesh);
  }

  const tiles = [];
  const stride = .24;
  let lastCenter = null;
  let oldestTile = 0;
  let tileCount = 0;
  const matrix = new THREE.Matrix4();
  const orientation = new THREE.Quaternion();
  const planeTilt = new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(1, 0, 0), -Math.PI / 2);
  const scale = new THREE.Vector3();
  const position = new THREE.Vector3();
  const up = new THREE.Vector3(0, 1, 0);

  function setInstance(mesh, slot, x, z, yaw, y, width, length, color) {
    orientation.setFromAxisAngle(up, yaw).multiply(planeTilt);
    position.set(x, y, z);
    scale.set(width, length, 1);
    matrix.compose(position, orientation, scale);
    mesh.setMatrixAt(slot, matrix);
    mesh.setColorAt(slot, color);
  }

  function saveTile(center, yaw, length) {
    const entry = { center: center.clone(), yaw, length };
    const slot = (oldestTile + tileCount) % soilCapacity;
    if (tileCount === soilCapacity) {
      tiles[oldestTile] = entry;
      oldestTile = (oldestTile + 1) % soilCapacity;
    } else {
      tiles.push(entry);
      tileCount++;
    }

    const baseSlot = tileCount === soilCapacity ? (oldestTile + tileCount - 1) % soilCapacity : slot;
    const base = new THREE.Color().setHSL(.055 + Math.random() * .01, .53 + Math.random() * .08, .145 + Math.random() * .035);
    setInstance(soilBase, baseSlot, center.x, center.z, yaw, groundHeightAt(center.x, center.z) + .004, workingWidth, length + .045, base);

    const furrowColor = new THREE.Color('#80583a');
    const fleckColor = new THREE.Color('#b08a57');
    for (let index = 0; index < furrowsPerTile; index++) {
      const across = (index - (furrowsPerTile - 1) / 2) * .285;
      const slot = baseSlot * furrowsPerTile + index;
      const furrowX = center.x - Math.cos(yaw) * across;
      const furrowZ = center.z + Math.sin(yaw) * across;
      setInstance(furrows, slot, furrowX, furrowZ, yaw, groundHeightAt(furrowX, furrowZ) + .008, .019, length * 1.01, index % 3 === 0 ? fleckColor : furrowColor);
    }
    for (let index = 0; index < clodsPerTile; index++) {
      const across = ((index * 1.71 + Math.floor(center.x * 17) * .37) % (workingWidth - .25)) - (workingWidth - .25) / 2;
      const along = (index % 2 ? -.26 : .24);
      const color = new THREE.Color().setHSL(.075 + index * .002, .48, .14 + index * .013);
      const clodX = center.x - Math.cos(yaw) * across + Math.sin(yaw) * along;
      const clodZ = center.z + Math.sin(yaw) * across + Math.cos(yaw) * along;
      setInstance(clods, baseSlot * clodsPerTile + index, clodX, clodZ, yaw + (index - 1) * .16, groundHeightAt(clodX, clodZ) + .014, .12, .055, color);
    }
    soilBase.count = Math.max(soilBase.count, baseSlot + 1);
    furrows.count = Math.max(furrows.count, (baseSlot + 1) * furrowsPerTile);
    clods.count = Math.max(clods.count, (baseSlot + 1) * clodsPerTile);
    soilBase.instanceMatrix.needsUpdate = true;
    furrows.instanceMatrix.needsUpdate = true;
    clods.instanceMatrix.needsUpdate = true;
    soilBase.instanceColor.needsUpdate = true;
    furrows.instanceColor.needsUpdate = true;
    clods.instanceColor.needsUpdate = true;
  }

  function processGround(distance) {
    const center = root.localToWorld(new THREE.Vector3(0, .02, 2.13));
    if (!lastCenter) {
      lastCenter = center;
      return;
    }
    const travel = center.clone().sub(lastCenter);
    let remaining = travel.length();
    if (remaining < .0001) return;
    const direction = travel.normalize();
    while (remaining >= stride) {
      const point = lastCenter.clone().addScaledVector(direction, stride);
      const bearing = Math.atan2(-direction.x, -direction.z);
      saveTile(lastCenter.clone().addScaledVector(direction, stride / 2), bearing, stride);
      lastCenter.copy(point);
      remaining -= stride;
    }
  }

  let attached = false;
  let lowered = false;
  let lift = .48;
  let rollerRotation = 0;
  const raisedParkPosition = tractor.root.localToWorld(new THREE.Vector3(2.8, 0, 4.6));
  const parkedHeading = tractor.root.rotation.y;
  root.position.copy(raisedParkPosition);
  root.rotation.y = parkedHeading;
  scene.add(root);

  return {
    root,
    parts,
    get attached() { return attached; },
    get lowered() { return lowered; },
    get lift() { return lift; },
    get workingWidth() { return workingWidth; },
    get workEnabled() { return attached && lowered && lift < .025; },
    get position() { return root.position; },
    attach() {
      tractor.root.attach(root);
      root.position.set(0, lift, 3.24);
      root.rotation.set(0, 0, 0);
      attached = true;
      lowered = false;
      lift = .48;
      lastCenter = null;
    },
    detach() {
      if (!attached) return;
      scene.attach(root);
      root.position.y = groundHeightAt(root.position.x, root.position.z) + lift;
      root.updateMatrixWorld(true);
      attached = false;
      lowered = false;
      lift = .48;
      lastCenter = null;
    },
    toggleLowered() {
      if (!attached) return false;
      lowered = !lowered;
      if (!lowered) {
        lastCenter = null;
      }
      return lowered;
    },
    update(delta, speed) {
      const target = lowered ? 0 : .48;
      lift += (target - lift) * (1 - Math.exp(-5 * delta));
      root.position.y = lift + (attached ? 0 : groundHeightAt(root.position.x, root.position.z));
      if (attached) {
        rollerRotation += speed * delta / .36;
        roller.rotation.x = rollerRotation;
        if (this.workEnabled && speed > .35) processGround();
        else if (speed <= .35) {
          lastCenter = null;
        }
      }
    }
  };
};

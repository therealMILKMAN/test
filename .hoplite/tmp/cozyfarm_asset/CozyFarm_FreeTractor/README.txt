COZY FARM — FREE TRACTOR & TRAILER (LOOPING DRIVE)  (Liray 3D)
Version 1.0

A free sample of the Cozy Farm — Crops & Props pack: a yellow toy-like tractor pulling a trailer with harvest crates,
with a seamless looping drive animation. Stylized low-poly for cozy, farming and life-sim games.
Formats: Blender (.blend), FBX, GLB (animation included in all three).

WHAT'S INSIDE — 10 meshes in one hierarchy
  Tractor_Root (empty)
    Tractor_Body, Tractor_SteeringWheel, Tractor_Wheel_RL, Tractor_Wheel_RR,
    Tractor_Steer_FL / Tractor_Steer_FR (empties, steer around Z) -> Tractor_Wheel_FL / Tractor_Wheel_FR,
    Tractor_Socket_Exhaust, Tractor_Socket_Hitch (empties)
  Trailer_Root (empty)
    Trailer_Body, Trailer_Cargo (crates of tomatoes, carrots, cabbages and a hay bale), Trailer_Wheel_L, Trailer_Wheel_R,
    Trailer_Socket_HitchRing (empty)
  Every wheel pivot is at its centre (roll = local Y). Forward = +X. Real-world scale in metres.

ANIMATION — "DriveLoop", 240 frames at 24 fps (10 s), seamless loop
  The tractor drives a full circle (5 m radius, counter-clockwise), front wheels steered, all wheels rolling,
  steering wheel turned, a light engine bounce on the body. The trailer follows on its own (smaller) circle and
  its hitch ring stays on the tractor hitch. Frame 240 flows straight back into frame 1.
  FBX: baked animation on the object hierarchy (Unity: set the clip to Loop Time; Unreal: import as a Level Sequence /
       or animate the root yourself and keep the wheel tracks).
  GLB: one animation clip containing all channels (Godot / three.js / Babylon: play it with loop on).
  To drive it yourself instead, delete the animation and move Tractor_Root; spin the wheels around local Y.

MATERIAL
  One material, M_FreeTractor: Textures/T_FreeTractor_BaseColor.png (sRGB) + T_FreeTractor_ORM.png
  (Linear: R = AO, G = roughness, B = metallic). Single colour (yellow) — no recolour mask in this free version.
  The full pack has the tractor and trailer in 6 colours, as separate parts, plus smoke, sheds and buildings.

FOLDERS
  Blender/CozyFarm_FreeTractor.blend   textures load from ../Textures
  FBX/CozyFarm_FreeTractor_Trailer_DriveLoop.fbx
  GLB/CozyFarm_FreeTractor_Trailer_DriveLoop.glb (textures embedded)
  Textures/

WANT THE WHOLE FARM?
  Cozy Stylized Farm Pack by Liray 3D — https://liray3d.itch.io/cozy-farm-pack
  20 crops x 8 models + variants, the tractor and trailer in 6 colours, barn, greenhouse, chicken coop, sheds,
  watering system, harvest crates, fruit trees and farm props.

LICENSE
  Free for personal and commercial projects (games, apps, videos, renders).
  You may not resell or redistribute these files as assets, on their own or in an asset pack.
  Not for use in training generative AI.

How this model was made
AI-assisted, human art-directed. Created with AI tools under the creative direction of Liray 3D — every shape, color and animation was reviewed and approved by hand. Each model passes a 6-stage manual QA: references, form, materials, rig & animations, export check in a clean scene, and a final "buyer's eye" review.

Support: Liray 3D on itch.io.

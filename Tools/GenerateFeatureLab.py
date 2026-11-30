"""Generate small, original and redistributable integration-test assets."""
import base64
import json
from pathlib import Path
import struct
import wave

root = Path(__file__).resolve().parents[1] / "Assets" / "FeatureLab"
components = {
    "Transform": {"Translation": [0, 0, 0], "Rotation": [0, 0, 0], "Scale": [1, 1, 1]},
    "Camera": {"VerticalFOV": 1.04719755, "NearClip": 0.1, "FarClip": 1000, "Primary": True},
    "Mesh": {"Asset": "Triangle.gltf", "BaseColor": [0.8, 0.4, 0.2], "Metallic": 0.2, "Roughness": 0.5},
    "Light": {"Color": [1, 0.95, 0.9], "Intensity": 3},
    "RigidBody": {"Type": "Dynamic", "Mass": 1, "HalfExtents": [0.5, 0.5, 0.5]},
    "Script": {"Asset": "Behavior.lua"},
    "Audio": {"Asset": "Silence.wav", "Gain": 0.5, "Loop": False},
}
scene = {"Version": 1, "NextID": 2, "Entities": [{"ID": 1, "Data": {"Name": "FeatureLab", "Components": components}}]}
prefab = {"Name": "Prefab", "Components": {name: None for name in components}}
prefab["Components"]["Transform"] = {"Translation": [0, 0, 0], "Rotation": [0, 0, 0], "Scale": [0.5, 0.5, 0.5]}
positions = struct.pack("<9f", -0.5, 0, 0, 0.5, 0, 0, 0, 1, 0)
mesh = {
    "asset": {"version": "2.0", "generator": "Lumen FeatureLab"},
    "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "material": 0}]}],
    "materials": [{"pbrMetallicRoughness": {"baseColorFactor": [0.8, 0.4, 0.2, 1], "metallicFactor": 0.2, "roughnessFactor": 0.5}}],
    "buffers": [{"byteLength": len(positions), "uri": "data:application/octet-stream;base64," + base64.b64encode(positions).decode()}],
    "bufferViews": [{"buffer": 0, "byteOffset": 0, "byteLength": len(positions), "target": 34962}],
    "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3", "min": [-0.5, 0, 0], "max": [0.5, 1, 0]}],
}
for name, document in [("Scene.json", scene), ("Prefab.json", prefab), ("Triangle.gltf", mesh)]:
    (root / name).write_text(json.dumps(document, indent=2) + "\n", encoding="utf-8", newline="\n")
with wave.open(str(root / "Silence.wav"), "wb") as audio:
    audio.setnchannels(1)
    audio.setsampwidth(2)
    audio.setframerate(48000)
    audio.writeframes(bytes(4800 * 2))

"""Black-box protocol and relocatable export tests using only the standard library."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def main():
    editor, runtime, assets, scratch = map(Path, sys.argv[1:])
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="lumen-", dir=scratch) as temporary:
        root = Path(temporary)
        project = root / "Project With Spaces Δοκιμή"
        shutil.copytree(assets, project)
        destination = root / "Export With Spaces"
        process = subprocess.Popen(
            [str(editor), "--project", str(project)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True, encoding="utf-8",
        )

        def command(payload, success=True):
            process.stdin.write(json.dumps(payload) + "\n")
            process.stdin.flush()
            response = json.loads(process.stdout.readline())
            assert response["ok"] is success, response
            return response.get("result")

        try:
            capabilities = command({"command": "capabilities"})
            assert capabilities["protocol"] == 1
            assert capabilities["rendering"] is False
            command({"command": "load", "path": "Scene.json"})
            before = command({"command": "list"})
            result = command({"command": "simulate", "frames": 120, "dt": 1 / 60})
            x = result["Entities"][0]["Data"]["Components"]["Transform"]["Translation"][0]
            assert abs(x - 2.0) < 0.0001, x
            assert command({"command": "list"}) == before
            created = command({"command": "create", "name": "Agent entity"})["id"]
            command({"command": "rename", "id": created, "name": "Renamed"})
            assert command({"command": "inspect", "id": created})["Name"] == "Renamed"
            command({"command": "set", "id": created, "component": "Light", "value": {"Color": [1, 0.5, 0], "Intensity": 2}})
            command({"command": "save_prefab", "id": created, "path": "AgentPrefab.json"})
            spawned = command({"command": "spawn", "path": "AgentPrefab.json"})["id"]
            assert spawned != created
            command({"command": "destroy", "id": spawned})
            command({"command": "destroy", "id": created})
            command({"command": "save", "path": "Authored.json"})
            command({"command": "load", "path": "Authored.json"})
            command({"command": "validate"})
            command({"command": "set", "id": 1, "component": "Transform", "value": None}, False)
            command({"command": "load", "path": "../outside.json"}, False)
            command({"command": "simulate", "frames": 1.5, "dt": 0.1}, False)
            command({"command": "simulate", "frames": 1, "dt": True}, False)
            command({"command": "export", "destination": str(project / "Nested"), "runtime": str(runtime)}, False)
            command({"command": "export", "destination": str(destination), "runtime": str(runtime)})
            command({"command": "export", "destination": str(destination), "runtime": str(runtime)}, False)
            process.stdin.write("{broken json\n")
            process.stdin.flush()
            assert json.loads(process.stdout.readline())["ok"] is False
            command({"command": "capabilities"})
        finally:
            process.stdin.close()
            process.wait(timeout=10)
            assert process.returncode == 0, process.stderr.read()

        relocated = root / "Relocated"
        destination.rename(relocated)
        environment = os.environ.copy()
        # A Windows export must not depend on compiler DLLs from the development PATH.
        if os.name == "nt":
            environment["PATH"] = str(Path(os.environ["SystemRoot"]) / "System32")
        exported = subprocess.run([str(relocated / runtime.name)], cwd=root,
                                  env=environment, capture_output=True, text=True, timeout=15)
        assert exported.returncode == 0, exported.stderr
        assert json.loads(exported.stdout)["ok"] is True
        if os.name != "nt":
            environment["PATH"] = str(relocated) + os.pathsep + environment["PATH"]
            from_path = subprocess.run([runtime.name], cwd=root, env=environment,
                                       capture_output=True, text=True, timeout=15)
            assert from_path.returncode == 0, from_path.stderr
        assert (relocated / "ThirdPartyNotices.txt").is_file()
        assert not list(relocated.glob("*Editor*"))
        invalid = subprocess.run([str(runtime), "--frames", "0"], capture_output=True, text=True, timeout=5)
        assert invalid.returncode != 0
        for value in ["0.125", "1.25e-1", "1"]:
            parsed = subprocess.run([str(runtime), "--project", str(assets), "--frames", "1", "--dt", value],
                                    capture_output=True, text=True, timeout=5)
            assert parsed.returncode == 0, parsed.stderr
            scene = json.loads(parsed.stdout)["scene"]
            assert scene["Entities"][0]["Data"]["Components"]["Transform"]["Translation"][0] == float(value)
        for value in ["nan", "inf", "1e999", "true", "\"0.1\"", "[0.1]", "0.1junk", " 0.1", "0.1 ", "0,1", "0x1p-1", "-1", "0"]:
            invalid = subprocess.run([str(runtime), "--project", str(assets), "--frames", "1", "--dt", value],
                                     capture_output=True, text=True, timeout=5)
            assert invalid.returncode != 0, value
            assert json.loads(invalid.stderr)["ok"] is False
    print("PASS protocol discovery, scene authoring, simulation isolation, errors, export, relocation, and runtime isolation")


if __name__ == "__main__":
    main()

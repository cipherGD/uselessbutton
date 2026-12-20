"""Run from the repository root with the built .geode file as the argument."""
import io
import json
from pathlib import Path
import re
import struct
import sys
import wave
import zipfile


with zipfile.ZipFile(sys.argv[1]) as archive:
    assert archive.testzip() is None
    manifest = json.loads(archive.read("mod.json"))
    assert manifest == json.loads(Path("mod.json").read_text(encoding="utf-8"))
    mod_id = manifest["id"]
    assert mod_id == "ciphergd.uselessbutton"
    assert Path(sys.argv[1]).name == f"{mod_id}.geode"
    dll = archive.read(f"{mod_id}.dll")
    pe = struct.unpack_from("<I", dll, 60)[0]
    assert dll[:2] == b"MZ" and dll[pe:pe + 6] == b"PE\0\0\x64\x86"
    assert struct.unpack_from("<H", dll, pe + 22)[0] & 0x2000  # IMAGE_FILE_DLL
    assert b"geodeImplicitEntry\0" in dll
    hooks = set(re.findall(rb"\[GEODE_MODIFY_NAME\] (\S+) ", dll))
    assert hooks == {b"MenuLayer::init"}, hooks
    assert b"total-clicks" in dll
    assert manifest["developer"] == "Cipher"
    assert "joke" in manifest["tags"]
    assert "main menu" in manifest["description"] and "click" in manifest["description"]
    assert archive.read("about.md") == Path("about.md").read_bytes()
    assert archive.read("logo.png").startswith(b"\x89PNG\r\n\x1a\n")
    settings = manifest["settings"]
    assert "jump-click" not in settings
    assert settings["sound"]["one-of"] == ["Mouse", "Click", "Tock", "Pop"]
    for key, default in {
        "sound": "Mouse", "volume": 50, "pitch": 100, "position": "Right",
        "shape": "Tile", "size": 37, "custom-image": "", "custom-sound": "",
    }.items():
        assert settings[key]["default"] == default, key
    print(f"{mod_id} {manifest['version']}: x64 DLL, Geode entry and main menu hook only")

    license_text = archive.read(f"resources/{mod_id}/Mouse-LICENSE.txt")
    assert license_text == Path("resources/Mouse-LICENSE.txt").read_bytes()
    assert b"Josh Comeau" in license_text and b"MIT License" in license_text
    for name in ("circle.png", "tile.png", "hex.png", "cursor.png",
                 "mouse.wav", "click.wav", "tock.wav", "pop.wav"):
        data = archive.read(f"resources/{mod_id}/{name}")
        assert data == (Path("resources") / name).read_bytes()
        if name.endswith(".png"):
            assert data.startswith(b"\x89PNG\r\n\x1a\n")
            assert struct.unpack_from(">II", data, 16) == (192, 192)
        else:
            with wave.open(io.BytesIO(data)) as audio:
                assert audio.getnchannels() == 1 and audio.getsampwidth() == 2
                n = audio.getnframes()
                assert audio.getframerate() == 48000 and 0 < n <= 4800
                samples = struct.unpack(f"<{n}h", audio.readframes(n))
                assert max(map(abs, samples)) < 32767
                assert max(map(abs, samples[:48])) > 1000  # no leading silence
                assert samples[-1] == 0
                print(f"{name}: {n / 48:g} ms")
    print("First-run settings, eight assets and the recording license verified.")

"""Compile dice.c and replace only the embedded WebAssembly in index.html."""
from pathlib import Path
import base64, subprocess, sys, tempfile
root = Path(__file__).resolve().parent
exports = "expected expectedAttack damage_mean damage_batch roll get_score get_failed get_damage get_used"
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp) / "dice.wasm"
    subprocess.run([sys.executable, "-m", "ziglang", "cc", "-target", "wasm32-freestanding",
                    "-Oz", "-nostdlib", "-Wl,--no-entry", "-s",
                    *["-Wl,--export=" + name for name in exports.split()],
                    "dice.c", "-o", str(out)], cwd=root, check=True)
    encoded = base64.b64encode(out.read_bytes()).decode()
page = root / "index.html"
text = page.read_text(encoding="utf8")
start = text.index("const wasmBase64='") + len("const wasmBase64='")
end = text.index("'", start)
page.write_text(text[:start] + encoded + text[end:], encoding="utf8")

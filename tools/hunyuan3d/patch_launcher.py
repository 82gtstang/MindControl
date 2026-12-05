"""Reuse a verified installed rasterizer for Hunyuan3D 2.0 only."""
import ast
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

root = Path(r"D:\3D\Hunyuan3D2_WinPortable")
launcher = root / "WinScripts-GUI" / "py" / "launcher.en.py"
python = root / "python_standalone" / "python.exe"
# Verify the installed module from outside the source tree first.
subprocess.run([str(python), "-c",
    "import torch,custom_rasterizer,custom_rasterizer_kernel; print(custom_rasterizer_kernel.__file__); assert (torch.ones(1,device='cuda')+1).item()==2"],
    cwd=str(root), check=True)

original = launcher.read_bytes()
source = original.decode("utf-8-sig").replace("\r\r\n", "\n").replace("\r\n", "\n").replace("\r", "\n")
marker = "# MindControl: reuse verified 2.0 rasterizer"
if marker in source:
    compile(source, str(launcher), "exec")
    if b"\r\r\n" in original:
        temp = launcher.with_name(launcher.name + ".mindcontrol.tmp")
        encoding = "utf-8-sig" if original.startswith(b"\xef\xbb\xbf") else "utf-8"
        temp.write_bytes(source.replace("\n", "\r\n").encode(encoding))
        os.replace(temp, launcher)
        print("Normalized patched launcher line endings")
    print("Launcher reuse patch already present and syntax verified")
    sys.exit(0)
tree = ast.parse(source)
functions = [node for node in ast.walk(tree) if isinstance(node,ast.FunctionDef) and node.name == "install_hy3d2"]
if len(functions) != 1:
    raise RuntimeError("Unexpected launcher version; refusing to patch")
fn = functions[0]
candidates = [node for node in ast.walk(fn) if isinstance(node, ast.If)
    and isinstance(node.test, ast.UnaryOp) and isinstance(node.test.op, ast.Not)
    and isinstance(node.test.operand, ast.Call)
    and isinstance(node.test.operand.func, ast.Name) and node.test.operand.func.id == "_install_and_copy"
    and len(node.test.operand.args) == 2
    and isinstance(node.test.operand.args[1], ast.Constant)
    and node.test.operand.args[1].value == "custom_rasterizer"]
if len(candidates) != 1:
    raise RuntimeError("Unexpected rasterizer setup block; refusing to patch")
lines = source.splitlines(keepends=True)
index = candidates[0].lineno - 1
line = lines[index]
if line.strip() != "if not _install_and_copy(":
    raise RuntimeError("Unexpected setup line")
indent = line[:len(line)-len(line.lstrip())]
helper = [
    marker,
    "import subprocess as _mc_subprocess",
    "import os as _mc_os",
    "_mc_python = _mc_os.path.join(RUN_PATH, 'python_standalone', 'python.exe')",
    "_mc_probe = _mc_subprocess.run([_mc_python, '-c', 'import torch, custom_rasterizer, custom_rasterizer_kernel'], cwd=RUN_PATH, capture_output=True)",
    "if _mc_probe.returncode == 0:",
    "    self.output_received.emit('Verified installed custom_rasterizer; skipping unnecessary recompilation.')",
]
lines[index:index+1] = [indent+s+"\n" for s in helper]+[indent+"if _mc_probe.returncode != 0 and not _install_and_copy(\n"]
patched = "".join(lines)
compile(patched, str(launcher), "exec")
backup = launcher.with_name(launcher.name + ".before-mindcontrol-rasterizer-fix")
if not backup.exists():
    shutil.copy2(launcher, backup)
elif backup.read_bytes() != original:
    raise RuntimeError("Existing backup differs from current original; refusing overwrite")
temp = launcher.with_name(launcher.name + ".mindcontrol.tmp")
temp.write_bytes(patched.replace("\n","\r\n").encode("utf-8-sig") if original.startswith(b"\xef\xbb\xbf") else patched.replace("\n","\r\n").encode("utf-8"))
os.replace(temp,launcher)
print("PATCH VERIFIED:", launcher)
print("Original backup:",backup)

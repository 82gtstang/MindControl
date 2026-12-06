import base64
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import time
import traceback
from urllib.error import HTTPError
from urllib.request import ProxyHandler, Request, build_opener

url = os.environ["HUNYUAN3D_URL"].rstrip("/")
work = Path(os.environ["HUNYUAN3D_WORK"])
refs = json.loads(Path("assets/pub-exterior/hd-reference-hashes.json").read_text(encoding="utf-8"))
import hashlib
name = sys.argv[1]
reference = work / "references" / (name + ".png")
image_bytes = reference.read_bytes()
if hashlib.sha256(image_bytes).hexdigest() != refs[name]:
    raise RuntimeError("HD source image checksum mismatch")
print("Using original full-resolution reference:", reference, len(image_bytes), flush=True)
opener = build_opener(ProxyHandler({}))

def call(path, payload=None, timeout=10):
    body = json.dumps(payload).encode() if payload is not None else None
    request = Request(url + path, data=body, headers={"Content-Type": "application/json"})
    with opener.open(request, timeout=timeout) as response:
        return response.read()

def validate_textured_glb(data):
    magic, version, length, json_size, json_type = struct.unpack_from("<4sIIII", data)
    if (magic, version, length, json_type) != (b"glTF", 2, len(data), 0x4E4F534A):
        raise ValueError("Invalid GLB header")
    scene = json.loads(data[20:20 + json_size])
    if not scene.get("meshes") or not any(
        "bufferView" in image or image.get("uri", "").startswith("data:")
        for image in scene.get("images", [])
    ):
        raise ValueError("GLB must include a mesh and embedded textures")
    if not any(
        "baseColorTexture" in material.get("pbrMetallicRoughness", {})
        for material in scene.get("materials", [])
    ):
        raise ValueError("GLB has no base color texture")

def result_files(value):
    # Gradio Model3D/File may return a downloaded path, FileData,
    # or a nested collection of FileData objects.
    if isinstance(value, (str, os.PathLike)):
        yield str(value)
    elif isinstance(value, dict):
        for key in ("path", "url", "name", "value", "file", "files"):
            if key in value:
                yield from result_files(value[key])
    elif isinstance(value, (tuple, list)):
        for item in value:
            yield from result_files(item)

def extract_textured_result(result):
    from urllib.parse import urlsplit
    preferred = result[1] if isinstance(result, (tuple, list)) and len(result) > 1 else result
    seen = set()
    errors = []
    # Prefer the textured model output; only accept GLBs with embedded
    # base-color textures, even if the endpoint returns extra outputs.
    for value in (preferred, result):
        for candidate in result_files(value):
            if candidate in seen:
                continue
            seen.add(candidate)
            try:
                parsed = urlsplit(candidate)
                if parsed.scheme in ("http", "https"):
                    origin = urlsplit(url)
                    if (parsed.scheme, parsed.netloc) != (origin.scheme, origin.netloc):
                        raise ValueError("Unexpected remote file origin")
                    if not parsed.path.lower().endswith(".glb"):
                        continue
                    with opener.open(candidate, timeout=180) as response:
                        data = response.read()
                else:
                    path = Path(candidate)
                    if path.suffix.lower() != ".glb":
                        continue
                    # Client downloads are scoped to this run.
                    path = path.resolve()
                    if not path.is_relative_to(work.resolve()):
                        raise ValueError("File not in this run's download directory")
                    data = path.read_bytes()
                validate_textured_glb(data)
                return data
            except (OSError, ValueError, struct.error) as error:
                errors.append(f"{type(error).__name__}: {error}")
    raise RuntimeError("No valid textured GLB in Gradio outputs; "
                       f"output type={type(result).__name__}; "
                       f"candidates={len(seen)}; errors={errors}")

def test_result_extractor():
    scene = {"meshes": [{}], "images": [{"bufferView": 0}],
             "materials": [{"pbrMetallicRoughness": {"baseColorTexture": {"index": 0}}}]}
    payload = json.dumps(scene).encode()
    payload += b" " * (-len(payload) % 4)
    data = struct.pack("<4sIIII", b"glTF", 2, 20+len(payload),
                       len(payload), 0x4E4F534A) + payload
    sample = work / "extractor-test.glb"
    sample.write_bytes(data)
    try:
        for result in [(None, str(sample)), (None, {"path": str(sample)}),
                       (None, {"value": [{"path": str(sample)}]})]:
            assert extract_textured_result(result) == data
        try:
            extract_textured_result({"path": str(work / "missing.glb")})
        except RuntimeError:
            pass
        else:
            raise AssertionError("Missing GLB was incorrectly accepted")
    finally:
        sample.unlink()
    print("Gradio output parser self-test passed", flush=True)

test_result_extractor()

# Probe only the configured private endpoint and local Gradio ports.
# Do not accept a generic web server as a Hunyuan instance.
configured = url
failures = []
for candidate in dict.fromkeys(("http://127.0.0.1:8080", "http://127.0.0.1:7860", configured)):
    url = candidate
    try:
        try:
            schema = json.loads(call("/openapi.json", timeout=5))
        except (OSError, ValueError):
            schema = {}
        if "post" in schema.get("paths", {}).get("/generate", {}):
            print("REST endpoint detected; checking whether resolution can be set",flush=True)
            break
        config = json.loads(call("/config", timeout=5))
        if any(dep.get("api_name") == "generation_all" for dep in config.get("dependencies", [])):
            break
        raise RuntimeError("No Hunyuan shape-and-texture endpoint")
    except (OSError, ValueError, RuntimeError) as error:
        failures.append(f"{candidate}: {error}")
else:
    raise RuntimeError("Hunyuan3D is not reachable. Start the portable Gradio server on the MSI or correct HUNYUAN3D_URL. " + "; ".join(failures))
print(f"Verified Hunyuan3D endpoint: {url}", flush=True)

try:
    api_schema = json.loads(call("/openapi.json"))
except (HTTPError, ValueError):
    api_schema = {}

if "post" in api_schema.get("paths", {}).get("/generate", {}):
    print("Using Hunyuan3D REST API", flush=True)

    def generate(encoded, folder):
        schema = api_schema["paths"]["/generate"]["post"]["requestBody"]["content"]["application/json"]["schema"]
        if "$ref" in schema:
            schema = api_schema["components"]["schemas"][schema["$ref"].rsplit("/",1)[-1]]
        properties = schema.get("properties", {})
        key = next((k for k in ("octree_resolution","geometry_resolution") if k in properties),None)
        if key is None:
            raise RuntimeError("REST API does not advertise octree/geometry resolution; refusing to silently use default")
        print("HUNYUAN GEOMETRY REQUEST",key,512,flush=True)
        return call("/generate", {"image": encoded, "texture": True, "type": "glb",
                                  "face_count": 40000,key:512}, timeout=7200)
else:
    config = json.loads(call("/config"))
    if not any(dep.get("api_name") == "generation_all" for dep in config.get("dependencies", [])):
        raise RuntimeError("The server has no Hunyuan3D Generate Shape and Texture endpoint")
    print("Using Hunyuan3D Gradio API", flush=True)
    packages = work / "packages"
    if not (packages / "gradio_client" / "__init__.py").is_file():
        subprocess.run([sys.executable, "-m", "pip", "install", "--disable-pip-version-check",
                        "--target", str(packages), "gradio_client==1.14.0"], check=True)
    sys.path.insert(0, str(packages))
    from gradio_client import Client, handle_file

    client = Client(url, download_files=work / "downloads", verbose=False)
    endpoint = client.view_api(print_info=False, return_format="dict")["named_endpoints"]["/generation_all"]
    image_input = next(
        parameter["parameter_name"] for parameter in endpoint["parameters"]
        if parameter["parameter_name"] in ("image", "mv_image_front")
    )

    def generate(encoded, folder):
        image = folder / "reference.png"
        image.write_bytes(base64.b64decode(encoded))
        parameters = {p["parameter_name"]:p for p in endpoint["parameters"]}
        print("Hunyuan generation parameters:",json.dumps(endpoint["parameters"],default=str),flush=True)
        key = next((k for k in ("octree_resolution","geometry_resolution") if k in parameters),None)
        if key is None:
            # Match slider labels as well, but never confuse texture size or render resolution.
            keys = [k for k,p in parameters.items() if "octree" in str(p.get("label","")).lower() and "resolution" in str(p.get("label","")).lower()]
            if len(keys)==1:key=keys[0]
        if key is None:raise RuntimeError("Installed Hunyuan endpoint does not expose octree resolution; no default substitution")
        p=parameters[key]
        choices=p.get("type",{}).get("enum")
        value="512" if choices and "512" in choices and 512 not in choices else 512
        if choices and value not in choices:raise RuntimeError("512 not allowed by endpoint: "+str(choices))
        print("HUNYUAN GEOMETRY REQUEST",key,value,"previous default",p.get("parameter_default"),flush=True)
        job = client.submit(api_name="/generation_all", **{image_input: handle_file(str(image)),key:value})
        try:
            deadline = time.monotonic() + 7200
            while not job.done():
                if time.monotonic() >= deadline:
                    raise TimeoutError("Gradio generation exceeded 120 minutes")
                temperatures = subprocess.run(
                    ["nvidia-smi", "--query-gpu=temperature.gpu", "--format=csv,noheader,nounits"],
                    capture_output=True, text=True, timeout=8, check=True)
                hottest = max(int(row.strip()) for row in temperatures.stdout.splitlines() if row.strip())
                if hottest >= 88:
                    raise RuntimeError(f"GPU temperature reached {hottest} C; requesting cancellation")
                print(f"Gradio status: {job.status()}; GPU temperature: {hottest} C", flush=True)
                time.sleep(15)
            result = job.result(timeout=30)
        except Exception as error:
            print(f"Gradio generation interrupted: {error}; requesting cancellation", flush=True)
            (work / "stop-generation.txt").write_text(str(error), encoding="utf-8")
            try:
                print(f"Gradio cancellation result: {job.cancel()}", flush=True)
            except Exception as cancel_error:
                print(f"Cancellation not confirmed: {cancel_error}", flush=True)
            raise
        return extract_textured_result(result)


name = sys.argv[1]
if name not in refs:
    raise ValueError("Unknown model: " + name)
folder = work / "exterior" / name
folder.mkdir(parents=True, exist_ok=True)
if (work / "stop-generation.txt").exists():
    sys.exit("Earlier request timed out; refusing to stack more GPU jobs")
print(f"Generating {name}", flush=True)
try:
    data = generate(base64.b64encode(image_bytes).decode("ascii"), folder)
    validate_textured_glb(data)
    temp = folder / (name + ".glb.part")
    temp.write_bytes(data)
    temp.replace(folder / (name + ".glb"))
    print(f"Verified {name}: {len(data):,} bytes", flush=True)
except Exception as error:
    traceback.print_exc()
    if isinstance(error, TimeoutError):
        (work / "stop-generation.txt").write_text(str(error), encoding="utf-8")
    sys.exit(1)

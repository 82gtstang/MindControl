"""Stage only explicitly manifested, SHA256-pinned ZIPs; do not publish drafts."""
import hashlib
import json
import os
import pathlib
import re
import subprocess
import zipfile

repo = os.environ["GITHUB_REPOSITORY"]
tag = os.environ["INBOX_TAG"]
out = pathlib.Path(os.environ["RUNNER_TEMP"]) / "mindcontrol-delivery"
out.mkdir(exist_ok=True)
manifest = json.loads(pathlib.Path("assets/delivery/manifest.json").read_text())
if manifest["schema"] != 1:
    raise RuntimeError("Unsupported manifest schema")

def gh(*args):
    return subprocess.check_output(["gh", "api", *args], text=True)

releases = json.loads(gh(f"repos/{repo}/releases?per_page=100"))
release = next((r for r in releases if r["tag_name"] == tag and r["draft"]), None)
if release is None:
    if any(r["tag_name"] == tag for r in releases):
        raise RuntimeError("Inbox tag belongs to a published release; refusing to expose assets")
    release = json.loads(gh("--method", "POST", f"repos/{repo}/releases",
        "-f", "tag_name="+tag, "-f", "target_commitish=main",
        "-f", "name=MindControl private draft asset inbox",
        "-f", "body=Upload approved ZIP packs here. Keep this release as a draft. Only SHA256-pinned files are installed.",
        "-F", "draft=true"))
print("DRAFT_INBOX", release["html_url"], "id", release["id"], flush=True)
assets = json.loads(gh(f"repos/{repo}/releases/{release['id']}/assets?per_page=100"))
records = []
seen = set()
for entry in manifest["packs"]:
    name, digest = entry["filename"], entry["sha256"]
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,100}\.zip", name) or name in seen:
        raise RuntimeError("Invalid or duplicate pack name")
    seen.add(name)
    if not re.fullmatch("[a-f0-9]{64}", digest) or not 0 < entry["bytes"] <= 2_000_000_000:
        raise RuntimeError("Invalid pack digest or size")
    if any(a["name"] == "delivered-"+digest+".json" and a["state"] == "uploaded" for a in assets):
        print("ALREADY_DELIVERED", name, digest, flush=True)
        continue
    if entry["source"] == "artifact":
        # The probe is deliberately run only on explicit runs, not every polling interval.
        if entry.get("probe") and os.environ["GITHUB_EVENT_NAME"] == "schedule":
            continue
        endpoint = f"repos/{repo}/actions/artifacts/{int(entry['artifact_id'])}/zip"
        accept = "application/vnd.github+json"
    elif entry["source"] == "draft_release":
        asset = next((a for a in assets if a["name"] == name and a["state"] == "uploaded"), None)
        if asset is None:
            print("AWAITING_UPLOAD", name, flush=True)
            continue
        if asset["size"] != entry["bytes"]:
            raise RuntimeError("Uploaded size differs from approved manifest: " + name)
        endpoint = f"repos/{repo}/releases/assets/{asset['id']}"
        accept = "application/octet-stream"
    else:
        raise RuntimeError("Unknown source type")
    dest = out / name
    # curl does not forward Authorization to a different redirect origin by default.
    subprocess.run(["curl","--fail","--silent","--show-error","--location","--retry","2",
        "-H", "Authorization: Bearer "+os.environ["GH_TOKEN"],
        "-H", "Accept: "+accept,
        "https://api.github.com/"+endpoint,"-o",str(dest)],check=True)
    with dest.open("rb") as f:
        h = hashlib.sha256()
        for chunk in iter(lambda: f.read(1024*1024), b""):
            h.update(chunk)
    if h.hexdigest() != digest or dest.stat().st_size != entry["bytes"]:
        dest.unlink()
        raise RuntimeError("SHA256 or size mismatch: "+name)
    with zipfile.ZipFile(dest) as z:
        names = z.namelist()
        if entry.get("required_entries") and sorted(names) != sorted(entry["required_entries"]):
            raise RuntimeError("Unexpected ZIP contents: "+name)
        if z.testzip() is not None:
            raise RuntimeError("Corrupt ZIP: "+name)
        for n in entry.get("required_entries", []):
            with z.open(n) as f:
                if f.read(4) != b"glTF":
                    raise RuntimeError("Invalid GLB: "+n)
    records.append({"filename":name,"sha256":digest,"bytes":entry["bytes"],"probe":bool(entry.get("probe"))})
    print("VERIFIED_ASSET", name, digest, flush=True)
(out/"receipt.json").write_text(json.dumps({"release_id":release["id"],"packs":records},indent=2))
with open(os.environ["GITHUB_OUTPUT"],"a") as f:
    f.write("ready="+("true" if records else "false")+"\n")

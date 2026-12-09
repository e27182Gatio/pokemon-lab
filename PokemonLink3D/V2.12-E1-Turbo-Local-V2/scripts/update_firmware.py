#!/usr/bin/env python3
"""Update only verified Wokwi firmware, no PlatformIO. Python 3.9+, macOS/Linux."""
import argparse
import contextlib
import datetime
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import urllib.parse
import zipfile

REPO = "e27182Gatio/pokemon-lab"
WORKFLOW = "e1-turbo-local-v2.yml"
ARTIFACT = "turbo-local-v2-wokwi"
PAIR = ("firmware.merged.bin", "firmware.elf")
ALL_FILES = PAIR + ("firmware.bin",)
LIMIT = 64 * 1024 * 1024
SHA = re.compile(r"^[0-9a-f]{64}$")
ROOT = Path(__file__).resolve().parents[1]

def require(ok, message):
    if not ok:
        raise RuntimeError(message)

def sha_file(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

class SafeRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        u = urllib.parse.urlparse(newurl)
        require(u.scheme == "https" and u.hostname and not u.username and not u.password,
                "Unsafe download redirect")
        new = super().redirect_request(req, fp, code, msg, headers, newurl)
        if new and u.hostname != "api.github.com":
            for key in ("Authorization", "authorization"):
                new.remove_header(key)
            new.unredirected_hdrs.pop("Authorization", None)
        return new

class GitHub:
    def __init__(self):
        require(shutil.which("gh"), "Install GitHub CLI: brew install gh; then gh auth login --hostname github.com")
        result = subprocess.run(["gh", "auth", "token", "--hostname", "github.com"],
                                capture_output=True, text=True, timeout=20)
        require(result.returncode == 0 and result.stdout.strip(),
                "GitHub CLI needs login: gh auth login --hostname github.com")
        self.token = result.stdout.strip()
        self.opener = urllib.request.build_opener(SafeRedirect())

    def open(self, path):
        require(path.startswith("/repos/" + REPO + "/"), "Unexpected API path")
        req = urllib.request.Request("https://api.github.com" + path,
            headers={"Accept": "application/vnd.github+json",
                     "User-Agent": "Pokemon-Link-3D-firmware-updater",
                     "X-GitHub-Api-Version": "2022-11-28"})
        # This header is sent only to the initial API host, not redirects.
        req.add_unredirected_header("Authorization", "Bearer " + self.token)
        return self.opener.open(req, timeout=60)

    def api(self, path):
        with self.open(path) as r:
            return json.load(r)

    def download(self, artifact, destination):
        expected = artifact["digest"].removeprefix("sha256:")
        require(SHA.fullmatch(expected), "GitHub artifact digest missing or invalid")
        total = 0
        with self.open("/repos/" + REPO + "/actions/artifacts/" + str(artifact["id"]) + "/zip") as r:
            with destination.open("wb") as f:
                while True:
                    chunk = r.read(1024 * 1024)
                    if not chunk:
                        break
                    total += len(chunk)
                    require(total <= LIMIT, "Artifact exceeds safety limit")
                    f.write(chunk)
        require(sha_file(destination) == expected, "GitHub ZIP SHA-256 mismatch; update rejected")

def latest(client):
    prefix = "/repos/" + REPO + "/actions/"
    # Choose newest successful main run, not most recent push or an untested run.
    data = client.api(prefix + "workflows/" + WORKFLOW + "/runs?branch=main&status=success&per_page=100")
    runs = sorted(data.get("workflow_runs", []),
                  key=lambda r: (r.get("created_at", ""), int(r["id"])), reverse=True)
    for run in runs:
        if run.get("status") != "completed" or run.get("conclusion") != "success" or run.get("head_branch") != "main":
            continue
        artifacts = client.api(prefix + "runs/" + str(run["id"]) + "/artifacts?per_page=100")
        matches = [a for a in artifacts.get("artifacts", []) if a.get("name") == ARTIFACT and not a.get("expired")]
        if not matches:
            continue
        artifact = max(matches, key=lambda a: int(a["id"]))
        require(re.fullmatch(r"sha256:[0-9a-f]{64}", artifact.get("digest") or ""), "Latest artifact lacks SHA-256")
        require(0 < int(artifact.get("size_in_bytes", 0)) <= LIMIT, "Unexpected artifact size")
        require(re.fullmatch(r"[0-9a-f]{40}", run.get("head_sha", "")), "Invalid commit identifier")
        return run, artifact
    raise RuntimeError("No successful main build with an unexpired artifact in the latest 100 runs")

def verify_pair(folder, hashes):
    for name in PAIR:
        p = folder / name
        require(p.is_file() and p.stat().st_size <= LIMIT, "Missing or oversized " + name)
        require(SHA.fullmatch(hashes.get(name, "")) and sha_file(p) == hashes[name], "SHA-256 mismatch: " + name)
    binpath = folder / PAIR[0]
    with binpath.open("rb") as f:
        require(f.read(1) == b"\xe9", "Invalid ESP32 bootloader")
        f.seek(0x8000)
        require(f.read(2) == b"\xaa\x50", "Invalid ESP32 partition table")
        f.seek(0x10000)
        require(f.read(1) == b"\xe9", "Invalid ESP32 application")
    with (folder / PAIR[1]).open("rb") as f:
        header = f.read(20)
    require(header[:4] == b"\x7fELF" and header[4:6] == b"\x01\x01" and header[18:20] == b"\x5e\x00",
            "ELF is not 32-bit little-endian Xtensa")

def verify_archive(archive, dest):
    # Never extract arbitrary ZIP paths, symlinks, or scripts. Only known files.
    with zipfile.ZipFile(archive) as z:
        names = z.namelist()
        require(len(names) == len(set(names)), "Duplicate ZIP entries")
        for n in ALL_FILES + ("SHA256SUMS.txt",):
            require(n in names, "Artifact missing " + n)
            entry = z.getinfo(n)
            require(not entry.is_dir() and entry.file_size <= LIMIT, "Invalid ZIP entry: " + n)
        require(sum(z.getinfo(n).file_size for n in ALL_FILES) <= LIMIT, "Expanded firmware exceeds limit")
        require(z.getinfo("SHA256SUMS.txt").file_size < 4096, "Invalid checksum manifest")
        hashes = {}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            parts = line.split()
            require(len(parts) == 2 and SHA.fullmatch(parts[0]) and parts[1] in ALL_FILES and parts[1] not in hashes,
                    "Malformed checksum manifest")
            hashes[parts[1]] = parts[0]
        require(set(hashes) == set(ALL_FILES), "Incomplete checksum manifest")
        for n in ALL_FILES:
            with z.open(n) as inp, (dest / n).open("wb") as out:
                shutil.copyfileobj(inp, out)
            require(sha_file(dest / n) == hashes[n], "Checksum mismatch: " + n)
    verify_pair(dest, hashes)
    return hashes

def atomic_text(path, content):
    fd, name = tempfile.mkstemp(prefix=".pl3d-", dir=path.parent)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.write(content)
            f.flush()
            os.fsync(f.fileno())
        os.replace(name, path)
    finally:
        if os.path.exists(name):
            os.unlink(name)

def config_paths(root, text, replacements=None):
    """Edit exactly two simple string keys in [wokwi]; preserve all other settings."""
    section = None
    found = {}
    lines = text.splitlines(keepends=True)
    for i, line in enumerate(lines):
        h = re.match(r"^\s*\[([^\]]+)\]\s*(?:#.*)?$", line.rstrip("\r\n"))
        if h:
            section = h[1].strip()
            continue
        if section != "wokwi":
            continue
        m = re.fullmatch(r"""(\s*)(firmware|elf)(\s*=\s*)(["'])([^"'\r\n]+)\4([ \t]*(?:#[^\r\n]*)?)(\r?\n)?""", line)
        if m:
            key = m[2]
            require(key not in found, "Duplicate Wokwi key " + key)
            p = (root / m[5]).resolve()
            require(not Path(m[5]).is_absolute() and p.is_relative_to(root.resolve()), "Firmware path outside workspace")
            found[key] = p
            if replacements:
                lines[i] = m[1] + key + m[3] + json.dumps(replacements[key]) + m[6] + (m[7] or "")
    require(set(found) == {"firmware", "elf"}, "wokwi.toml needs simple firmware and elf strings in [wokwi]")
    return found, "".join(lines)

def current_config(root):
    path = root / "wokwi.toml"
    require(path.is_file() and not path.is_symlink(), "Open a Wokwi workspace with a regular wokwi.toml")
    text = path.read_text()
    paths, _ = config_paths(root, text)
    return path, text, paths

def relative_pair(root, folder):
    return {"firmware": (folder / PAIR[0]).relative_to(root).as_posix(),
            "elf": (folder / PAIR[1]).relative_to(root).as_posix()}

def timestamp():
    return datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")

@contextlib.contextmanager
def locked(root):
    store = root / ".firmware"
    require(not store.is_symlink(), "Unexpected .firmware symlink")
    store.mkdir(exist_ok=True)
    with (store / "update.lock").open("a") as f:
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise RuntimeError("Another firmware task is already running")
        yield store

def backup(root, store, text, paths):
    exists = [paths[k].is_file() for k in ("firmware", "elf")]
    if not any(exists):
        print("No previous firmware found; first installation")
        return None
    require(all(exists), "Existing BIN/ELF pair incomplete; repair or move it before updating")
    backups = store / "backups"
    backups.mkdir(exist_ok=True)
    folder = backups / timestamp()
    with tempfile.TemporaryDirectory(dir=backups, prefix=".stage-") as temp:
        stage = Path(temp)
        for key, name in zip(("firmware", "elf"), PAIR):
            shutil.copyfile(paths[key], stage / name)
        hashes = {name: sha_file(stage / name) for name in PAIR}
        verify_pair(stage, hashes)
        (stage / "wokwi.previous.toml").write_text(text)
        (stage / "metadata.json").write_text(json.dumps({"hashes": hashes, "kind": "backup"}, indent=2))
        stage.rename(folder)
    print("Backup:", folder.relative_to(root))
    return folder

def update(root, client):
    with locked(root) as store:
        config, text, paths = current_config(root)
        run, artifact = latest(client)
        print("Latest successful available V2:", run["id"], run["head_sha"][:12])
        versions = store / "versions"
        versions.mkdir(exist_ok=True)
        folder = versions / (str(run["id"]) + "-" + str(artifact["id"]))
        if folder.exists():
            meta = json.loads((folder / "metadata.json").read_text())
            require(meta["digest"] == artifact["digest"] and meta["commit"] == run["head_sha"], "Cached version metadata mismatch")
            verify_pair(folder, meta["hashes"])
            require(sha_file(folder / "firmware.bin") == meta["hashes"]["firmware.bin"], "Cached application checksum mismatch")
        else:
            with tempfile.TemporaryDirectory(dir=versions, prefix=".stage-") as tmp:
                stage = Path(tmp)
                archive = stage / "artifact.zip"
                client.download(artifact, archive)
                # Verify independently of the transport implementation.
                require(sha_file(archive) == artifact["digest"].removeprefix("sha256:"), "Artifact digest mismatch")
                hashes = verify_archive(archive, stage)
                archive.unlink()
                (stage / "metadata.json").write_text(json.dumps({"run": run["id"], "artifact": artifact["id"],
                    "commit": run["head_sha"], "digest": artifact["digest"], "hashes": hashes}, indent=2))
                stage.rename(folder)
        desired = relative_pair(root, folder)
        _, newtext = config_paths(root, text, desired)
        if all(paths[k] == (root / desired[k]).resolve() for k in desired):
            print("Already up to date; verified BIN + ELF")
            return
        require(config.read_text() == text, "wokwi.toml changed during download; retry")
        backup(root, store, text, paths)
        require(config.read_text() == text, "wokwi.toml changed; no activation")
        atomic_text(config, newtext)
        print("UPDATE OK:", folder.relative_to(root))
        print("Start Wokwi again. Diagram, profiles and source code unchanged.")

def restore(root):
    with locked(root) as store:
        config, text, paths = current_config(root)
        backups = store / "backups"
        options = sorted((p for p in backups.iterdir() if p.is_dir() and not p.name.startswith(".")), reverse=True) if backups.is_dir() else []
        require(options, "No backup available")
        folder = options[0]
        meta = json.loads((folder / "metadata.json").read_text())
        verify_pair(folder, meta["hashes"])
        desired = relative_pair(root, folder)
        if all(paths[k] == (root / desired[k]).resolve() for k in desired):
            print("Latest backup already active")
            return
        _, newtext = config_paths(root, text, desired)
        require(config.read_text() == text, "wokwi.toml changed; retry")
        backup(root, store, text, paths)
        atomic_text(config, newtext)
        print("RESTORE OK:", folder.relative_to(root), "| restart Wokwi")

def install_tasks(root):
    dest = root / ".vscode" / "tasks.json"
    dest.parent.mkdir(exist_ok=True)
    data = json.loads(dest.read_text()) if dest.exists() else {"version": "2.0.0", "tasks": []}
    tasks = data.setdefault("tasks", [])
    for label, command in (("Pokemon Link 3D: Actualizar firmware V2", "update"),
                           ("Pokemon Link 3D: Restaurar firmware anterior", "restore"),
                           ("Pokemon Link 3D: Estado del firmware", "status")):
        tasks[:] = [t for t in tasks if t.get("label") != label]
        tasks.append({"label": label, "type": "process", "command": "python3",
                      "args": ["scripts/update_firmware.py", command],
                      "options": {"cwd": "${workspaceFolder}"}, "problemMatcher": [],
                      "presentation": {"reveal": "always", "panel": "dedicated"}})
    atomic_text(dest, json.dumps(data, indent=2, ensure_ascii=False) + "\n")
    print("VS Code tasks installed. Existing tasks preserved.")

def status(root):
    _, _, paths = current_config(root)
    for key, path in paths.items():
        print(key + ":", path.relative_to(root), "|", sha_file(path) if path.is_file() else "MISSING")
    folder = paths["firmware"].parent
    if folder == paths["elf"].parent and (folder / "metadata.json").is_file():
        print((folder / "metadata.json").read_text())

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("command", choices=["update", "restore", "status", "install-tasks"])
    p.add_argument("--workspace", type=Path, default=ROOT)
    args = p.parse_args()
    root = args.workspace.resolve()
    try:
        if args.command == "update":
            update(root, GitHub())
        elif args.command == "restore":
            restore(root)
        elif args.command == "install-tasks":
            install_tasks(root)
        else:
            status(root)
    except (RuntimeError, OSError, ValueError, KeyError, zipfile.BadZipFile, subprocess.SubprocessError) as e:
        print("ERROR:", e, file=sys.stderr)
        return 1
    return 0

if __name__ == "__main__":
    sys.exit(main())

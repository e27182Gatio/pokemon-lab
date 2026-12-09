import hashlib
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
import zipfile

spec = importlib.util.spec_from_file_location("updater", Path(__file__).resolve().parents[1] / "scripts/update_firmware.py")
u = importlib.util.module_from_spec(spec)
spec.loader.exec_module(u)

def sample(version):
    binary = bytearray(0x10040)
    binary[0] = binary[0x10000] = 0xe9
    binary[0x8000:0x8002] = b"\xaa\x50"
    binary[-1] = version
    elf = bytearray(128)
    elf[:6] = b"\x7fELF\x01\x01"
    elf[18:20] = b"\x5e\x00"
    elf[-1] = version
    return {"firmware.merged.bin": bytes(binary), "firmware.elf": bytes(elf), "firmware.bin": b"\xe9" + bytes([version])}

def digest(data):
    return hashlib.sha256(data).hexdigest()

class Fake:
    def __init__(self, archive, bad_digest=False):
        self.archive = archive
        self.artifact = {"id": 42, "name": u.ARTIFACT, "expired": False, "size_in_bytes": archive.stat().st_size,
                         "digest": "sha256:" + ("0"*64 if bad_digest else u.sha_file(archive))}
    def api(self, path):
        if "/workflows/" in path:
            return {"workflow_runs": [
                {"id": 9, "head_branch":"main","status":"completed","conclusion":"failure","created_at":"2026-12-10","head_sha":"f"*40},
                {"id": 8, "head_branch":"main","status":"completed","conclusion":"success","created_at":"2026-12-09","head_sha":"a"*40},
                {"id": 7, "head_branch":"main","status":"completed","conclusion":"success","created_at":"2026-12-08","head_sha":"b"*40},
            ]}
        if "/runs/8/" in path:
            return {"artifacts":[{"id":999,"name":u.ARTIFACT,"expired":True}]}
        if "/runs/7/" in path:
            return {"artifacts":[self.artifact]}
        raise AssertionError(path)
    def download(self, artifact, dest):
        dest.write_bytes(self.archive.read_bytes())

class UpdaterTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for name, value in sample(1).items():
            (self.root/name).write_bytes(value)
        self.config = self.root/"wokwi.toml"
        self.original = '[wokwi]\nversion = 1\nfirmware = "firmware.merged.bin" # keep\nelf = "firmware.elf"\n\n[[net.forward]]\nfrom = "localhost:8080"\nto = "target:80"\n'
        self.config.write_text(self.original)
        (self.root/"diagram.json").write_text('{"custom":true}')
        self.archive = self.root/"remote.zip"
        self.make_zip()
    def make_zip(self, invalid=False, extra=False, bad_elf=False):
        files = sample(2)
        if bad_elf:
            files["firmware.elf"] = b"bad"
        sums = "".join(f"{digest(v)}  {k}\n" for k,v in files.items())
        if invalid:
            files["firmware.elf"] += b"corrupt"
        with zipfile.ZipFile(self.archive,"w") as z:
            for name,value in files.items():
                z.writestr(name,value)
            z.writestr("SHA256SUMS.txt",sums)
            if extra:
                z.writestr("../escape.txt", "never extract")
                z.writestr("scripts/malicious.py", "never execute")
    def paths(self):
        return u.current_config(self.root)[2]
    def assert_unchanged(self):
        self.assertEqual(self.config.read_text(),self.original)
        self.assertEqual((self.root/"firmware.elf").read_bytes(),sample(1)["firmware.elf"])
        self.assertEqual((self.root/"diagram.json").read_text(),'{"custom":true}')
    def test_latest_excludes_failure_expired(self):
        run,a = u.latest(Fake(self.archive))
        self.assertEqual(run["id"],7)
        self.assertEqual(a["id"],42)
    def test_update_rollback_and_repeat(self):
        u.update(self.root,Fake(self.archive))
        self.assertEqual(self.paths()["firmware"].read_bytes(),sample(2)["firmware.merged.bin"])
        self.assertEqual(self.paths()["elf"].read_bytes(),sample(2)["firmware.elf"])
        self.assertIn("# keep",self.config.read_text())
        self.assertIn('from = "localhost:8080"',self.config.read_text())
        self.assertEqual((self.root/"diagram.json").read_text(),'{"custom":true}')
        self.assertEqual((self.root/"firmware.elf").read_bytes(),sample(1)["firmware.elf"])
        backups=self.root/".firmware/backups"
        self.assertEqual(len(list(backups.iterdir())),1)
        u.update(self.root,Fake(self.archive))
        self.assertEqual(len(list(backups.iterdir())),1)
        u.restore(self.root)
        self.assertEqual(self.paths()["elf"].read_bytes(),sample(1)["firmware.elf"])
        self.assertEqual(len(list(backups.iterdir())),2)
        u.update(self.root,Fake(self.archive))
        self.assertEqual(self.paths()["elf"].read_bytes(),sample(2)["firmware.elf"])
    def test_bad_archive_digest(self):
        with self.assertRaisesRegex(RuntimeError,"digest"):
            u.update(self.root,Fake(self.archive,bad_digest=True))
        self.assert_unchanged()
    def test_bad_binary_hash(self):
        self.make_zip(invalid=True)
        with self.assertRaisesRegex(RuntimeError,"Checksum"):
            u.update(self.root,Fake(self.archive))
        self.assert_unchanged()
    def test_bad_elf(self):
        self.make_zip(bad_elf=True)
        with self.assertRaisesRegex(RuntimeError,"Xtensa"):
            u.update(self.root,Fake(self.archive))
        self.assert_unchanged()
    def test_never_extract_other_paths(self):
        self.make_zip(extra=True)
        u.update(self.root,Fake(self.archive))
        self.assertFalse(list(self.root.rglob("escape.txt")))
        self.assertFalse(list(self.root.rglob("malicious.py")))
    def test_no_overwrite_on_incomplete_old_pair(self):
        (self.root/"firmware.elf").unlink()
        with self.assertRaisesRegex(RuntimeError,"incomplete"):
            u.update(self.root,Fake(self.archive))
        self.assertEqual(self.config.read_text(),self.original)
    def test_reject_external_path(self):
        self.config.write_text(self.original.replace('"firmware.elf"','"../firmware.elf"'))
        with self.assertRaisesRegex(RuntimeError,"outside"):
            u.update(self.root,Fake(self.archive))
    def test_restore_corrupted_backup_rejected(self):
        u.update(self.root,Fake(self.archive))
        current=self.config.read_text()
        backup=next((self.root/".firmware/backups").iterdir())
        (backup/"firmware.elf").write_bytes(b"broken")
        with self.assertRaisesRegex(RuntimeError,"SHA-256 mismatch"):
            u.restore(self.root)
        self.assertEqual(self.config.read_text(),current)
    def test_tasks_idempotent_preserve(self):
        dest=self.root/".vscode/tasks.json";dest.parent.mkdir()
        dest.write_text(json.dumps({"version":"2.0.0","tasks":[{"label":"Existing custom task"}]}))
        u.install_tasks(self.root);u.install_tasks(self.root)
        tasks=json.loads(dest.read_text())["tasks"]
        self.assertEqual(len(tasks),4)
        self.assertEqual(tasks[0]["label"],"Existing custom task")
        self.assertEqual(tasks[1]["options"]["cwd"],"${workspaceFolder}")

if __name__ == "__main__":
    unittest.main()

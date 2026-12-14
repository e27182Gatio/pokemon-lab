import importlib.util
import pathlib
import subprocess
import tempfile
import unittest
from unittest.mock import patch, Mock

ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("sim_client", ROOT / "scripts/sim_client.py")
sim = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sim)

class TestProtocol(unittest.TestCase):
    def test_native_decoder(self):
        with tempfile.TemporaryDirectory() as d:
            d = pathlib.Path(d)
            for i in range(24):
                for shiny in range(2):
                    for size in (80,100):
                        (d/f"{i}-{shiny}-{size}.pk3").write_bytes(sim.make_pk3("totodile", bool(shiny), size, i))
            exe = d/"test"
            subprocess.run(["g++","-std=c++17","-O2","-fsanitize=undefined","-fno-sanitize-recover=undefined","-I",str(ROOT/"include"),str(ROOT/"tests/native.cpp"),"-o",str(exe)],check=True)
            subprocess.run([str(exe),str(d)],check=True)
    def test_dual_uart(self):
        with tempfile.TemporaryDirectory() as d:
            d = pathlib.Path(d)
            pk = d/"sample.pk3"
            pk.write_bytes(sim.make_pk3("charizard", True, 100, 11))
            exe = d/"dual"
            subprocess.run(["g++","-std=c++17","-O2","-fsanitize=undefined","-fno-sanitize-recover=undefined","-I",str(ROOT/"include"),str(ROOT/"tests/dual.cpp"),"-o",str(exe)],check=True)
            subprocess.run([str(exe),str(pk)],check=True)
    def test_rfc2217_options(self):
        fake = Mock()
        with patch.dict("sys.modules", {"serial": fake}):
            sim.open_serial(4000)
        fake.serial_for_url.assert_called_once_with("rfc2217://127.0.0.1:4000", baudrate=115200, timeout=0.25)
    def test_crc_and_species(self):
        self.assertEqual(sim.crc(b"123456789"),0xcbf43926)
        for species in sim.SPECIES:
            for size in (80,100):
                p=sim.make_pk3(species,True,size)
                self.assertEqual(len(p),size)
                self.assertTrue(sim.frame(p).startswith(f"PUT {sim.crc(p):08X} "))

if __name__ == "__main__":
    unittest.main()

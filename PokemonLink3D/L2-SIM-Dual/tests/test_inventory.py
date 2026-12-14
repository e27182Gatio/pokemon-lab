import pathlib, tempfile, subprocess, unittest, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"scripts"))
import sim_client as sim
class InventoryTest(unittest.TestCase):
 def test_inventory(self):
    with tempfile.TemporaryDirectory() as d:
        d=pathlib.Path(d);files=[]
        for i in range(30):
            p=d/f"{i}.pk3";p.write_bytes(sim.make_pk3("totodile",i>=24,100,i%24));files.append(str(p))
        exe=d/"inventory"
        subprocess.run(["g++","-std=c++17","-O2","-fsanitize=undefined","-fno-sanitize-recover=undefined","-I",str(ROOT/"include"),str(ROOT/"tests/inventory.cpp"),"-o",str(exe)],check=True)
        subprocess.run([str(exe),*files],check=True)

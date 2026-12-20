import pathlib, tempfile, sys, zlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
import backup
data=pathlib.Path(sys.argv[1]).read_bytes()
crc=f"{zlib.crc32(data):08X}"
def fake(port, cmd, prefix):
    if cmd == 'STATUS': return 'OK STATUS count=1 revision=2 bank=1'
    if cmd == 'BANK 1': return 'OK BANK 1'
    if cmd == 'GET 30': return f'PK3 30 {crc} {data.hex()}'
    raise RuntimeError('ERR EMPTY')
backup.query=fake
with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    result=backup.export_bank(None,1,root)
    assert (root/result["records"][0]["file"]).read_bytes()==data
    crc="00000000"
    try: backup.export_bank(None,1,root)
    except RuntimeError as e: assert "CRC" in str(e)
    else: raise AssertionError("CRC accepted")
print("PASS backup, sparse slot 30 and corrupted CRC")

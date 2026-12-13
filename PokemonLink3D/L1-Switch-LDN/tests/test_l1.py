import importlib.util
import unittest
from pathlib import Path
from types import SimpleNamespace
spec = importlib.util.spec_from_file_location("l1", Path(__file__).resolve().parents[1] / "link_l1.py")
l1 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(l1)

class FakeRadio:
    def __init__(self, target="esp32s3", status="idle"):
        self.info = SimpleNamespace(target=target, version=1)
        self.reply = status
        self.closed = False
    def status(self):
        if isinstance(self.reply, Exception):
            raise self.reply
        return self.reply
    def close(self):
        self.closed = True

class L1Test(unittest.TestCase):
    def run_radio(self, radio):
        def open_radio(port, **kwargs):
            self.assertEqual(port, "/dev/cu.usbmodem1")
            self.assertEqual(kwargs, {"fast_baud":0,"check_protocol":True})
            return radio
        return l1.probe(open_radio, "/dev/cu.usbmodem1")
    def test_hello_status(self):
        r=FakeRadio()
        result=self.run_radio(r)
        self.assertEqual(result["state"],"RADIO_READY")
        self.assertFalse(result["switch_detected"])
        self.assertFalse(result["trade_validated"])
        self.assertTrue(r.closed)
    def test_wrong_target(self):
        r=FakeRadio(target="esp32c3")
        with self.assertRaisesRegex(RuntimeError,"Unexpected radio"):
            self.run_radio(r)
        self.assertTrue(r.closed)
    def test_empty_status(self):
        r=FakeRadio(status="")
        with self.assertRaisesRegex(RuntimeError,"Empty"):
            self.run_radio(r)
        self.assertTrue(r.closed)
    def test_timeout(self):
        r=FakeRadio(status=TimeoutError("timeout"))
        with self.assertRaises(TimeoutError):
            self.run_radio(r)
        self.assertTrue(r.closed)
    def test_open_failed(self):
        def no_radio(*a,**k): raise TimeoutError("HELLO timeout")
        with self.assertRaises(TimeoutError):
            l1.probe(no_radio,"/dev/cu.usbmodem1")
    def test_locked_target(self):
        self.assertEqual(l1.LOCK["target"],"esp32s3")
        self.assertEqual(l1.LOCK["revision"],"bf735dc6f36d26df7feef15f3f91be44eea8df4f")

if __name__ == "__main__":
    unittest.main()

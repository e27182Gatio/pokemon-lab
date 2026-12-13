#!/usr/bin/env python3
"""Live two-board RFC2217 tests, requires running Wokwi and visible simulator."""
import argparse
import time
import sim_client as sim

def ui_status(ui):
    ui.reset_input_buffer()
    ui.write(b"\nSTATUS\n")
    line=sim.wait_reply(ui,"UI STATUS",timeout=10)
    return dict(x.split("=",1) for x in line.split()[2:])
def expect(ui, timeout=75, **wanted):
    end=time.monotonic()+timeout
    while time.monotonic()<end:
        status=ui_status(ui)
        if all(status.get(k)==str(v) for k,v in wanted.items()):
            return status
        time.sleep(.4)
    raise AssertionError(f"Expected {wanted}, last {status}")
def send(host,pk):
    sim.hello(host)
    result=sim.command(host,sim.frame(pk),"OK ")
    assert result in ("OK STORED","OK DUPLICATE")
    sim.command(host,"END","OK END")
def run(host,ui):
    sim.hello(host)
    sim.command(host,"DUAL ON","OK DUAL ON")
    p=sim.make_pk3("totodile",False,100,7)
    send(host,p)
    expect(ui,online=1,has=1,species=158,crc=f"{sim.crc(p):08X}")
    # Inject a corrupted UART response and observe receiver's error counter.
    n=int(ui_status(ui)["rejected"])
    sim.command(host,"DUAL BAD","OK DUAL BAD")
    end=time.monotonic()+75
    while int(ui_status(ui)["rejected"])<=n:
        if time.monotonic()>end: raise AssertionError("Bad UART frame not rejected")
        time.sleep(.4)
    expect(ui,online=1,crc=f"{sim.crc(p):08X}")
    sim.command(host,"DUAL OFF","OK DUAL OFF")
    try:
        expect(ui,online=0,has=1,crc=f"{sim.crc(p):08X}")
        q=sim.make_pk3("pikachu",True,80,23)
        send(host,q)
        expect(ui,online=0,crc=f"{sim.crc(p):08X}")
    finally:
        sim.command(host,"DUAL ON","OK DUAL ON")
    expect(ui,online=1,species=25,shiny=1,crc=f"{sim.crc(q):08X}")
    old=int(ui_status(ui)["detail"])
    ui.write(b"DETAIL\n")
    expect(ui,detail=1-old)
    ui.write(b"REFRESH\n")
    expect(ui,online=1)
    print("DUAL LIVE PASS: transfer, bad CRC, loss, stale cache, recovery, UI actions (serial injection, not physical tap)")
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("command",choices=["suite","off","on","bad","status"])
    args=p.parse_args()
    with sim.open_serial(4000) as host,sim.open_serial(4001) as ui:
        if args.command=="suite":run(host,ui)
        elif args.command=="status":print(ui_status(ui))
        else:sim.command(host,"DUAL "+args.command.upper(),"OK DUAL "+args.command.upper())
if __name__=="__main__":main()

#!/usr/bin/env python3
"""L2 local test client. No real Switch connection."""
import argparse, pathlib, re, time
import sim_client as sim
def transact(ser,cmd,expected):
    ser.write((cmd+"\n").encode());return sim.wait_reply(ser,expected)
def begin(ser):
    ser.reset_input_buffer();ser.write(b"\nEND\n");sim.wait_reply(ser,"OK END");transact(ser,"HELLO","OK HELLO L2-SIM")
def send(ser,pk):
    begin(ser);result=transact(ser,sim.frame(pk),"OK ")
    assert result in ("OK STORED","OK DUPLICATE"),result
    info=sim.wait_reply(ser,"INFO ")
    assert f"crc={sim.crc(pk):08X}" in info
    transact(ser,"END","OK END");return info
def read_slot(ser,slot):
    line=transact(ser,f"GET {slot}","PK3 ")
    _,idx,crc,data=line.split();pk=bytes.fromhex(data)
    assert int(idx)==slot and len(pk) in (80,100) and sim.crc(pk)==int(crc,16)
    return pk
def listing(ser,cmd):
    ser.reset_input_buffer()
    ser.write((cmd+"\n").encode())
    # read lines without discarding history records.
    end=time.monotonic()+60;lines=[];pending=bytearray()
    while time.monotonic()<end:
        b=ser.read(1)
        if not b:continue
        if b==b"\n":
            line=pending.decode("ascii",errors="replace").strip();pending.clear()
            if line==f"OK {cmd}":return lines
            if line:print(line);lines.append(line)
        elif len(pending)<512:pending.extend(b)
    raise TimeoutError(cmd)
def snapshot(ser):
    return sorted(listing(ser,"LIST"))
def persistence(ser):
    before=snapshot(ser);history=listing(ser,"HISTORY")
    if not before:raise RuntimeError("Store a test record first")
    transact(ser,"END","OK END");transact(ser,"REBOOT","OK REBOOT")
    boot=sim.wait_reply(ser,"L2-SIM LINK READY",timeout=90)
    assert "restored=1" in boot and "NVS=OK" in boot
    assert snapshot(ser)==before and listing(ser,"HISTORY")==history
    print("L2 PERSISTENCE PASS: inventory and history unchanged")
def export(ser,slot,out,confirm):
    pk=read_slot(ser,slot)
    # Exclusive create; never overwrite an existing file.
    with out.open("xb") as f:f.write(pk)
    assert out.read_bytes()==pk
    print(f"EXPORTED SIM: {out} | CRC {sim.crc(pk):08X}")
    if confirm:
        transact(ser,"END","OK END")
        transact(ser,f"SEND {slot} {sim.crc(pk):08X} CONFIRM","OK SENT_SIM")
        print("OUT SIM committed; exported PK3 remains on Mac")
    else:print("Slot retained. Use --confirm with a new output filename to simulate removal.")
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("command",choices=["send","status","list","history","export","persistence","suite"])
    p.add_argument("--species",choices=sim.SPECIES,default="totodile");p.add_argument("--shiny",action="store_true");p.add_argument("--size",type=int,choices=[80,100],default=100);p.add_argument("--permutation",type=int,choices=range(24),default=0)
    p.add_argument("--slot",type=int,choices=range(1,31),default=1);p.add_argument("--output",type=pathlib.Path,default=pathlib.Path("export-sim.pk3"));p.add_argument("--confirm",action="store_true")
    a=p.parse_args()
    with sim.open_serial(4000) as ser:
        if a.command=="send":send(ser,sim.make_pk3(a.species,a.shiny,a.size,a.permutation))
        elif a.command=="status":transact(ser,"STATUS","OK STATUS")
        elif a.command=="list":listing(ser,"LIST")
        elif a.command=="history":listing(ser,"HISTORY")
        elif a.command=="export":export(ser,a.slot,a.output,a.confirm)
        elif a.command=="persistence":persistence(ser)
        else:
            before=snapshot(ser)
            if before:raise RuntimeError("Suite fills all slots. Use a fresh empty L2 simulation; no existing records erased.")
            for i in range(30):send(ser,sim.make_pk3("totodile",i>=24,100,i%24))
            assert len(snapshot(ser))==30
            begin(ser);transact(ser,sim.frame(sim.make_pk3("pikachu")),"ERR FULL");transact(ser,"END","OK END")
            pk=read_slot(ser,1)
            transact(ser,f"SEND 1 {sim.crc(pk)^1:08X} CONFIRM","ERR STALE")
            assert len(snapshot(ser))==30
            transact(ser,f"SEND 1 {sim.crc(pk):08X} CONFIRM","OK SENT_SIM")
            assert len(snapshot(ser))==29
            send(ser,sim.make_pk3("pikachu",True,80,23));assert len(snapshot(ser))==30
            persistence(ser)
            print("L2 LIVE PASS: 30 slots, full, stale CRC, simulated removal, refill and reboot")
if __name__=="__main__":main()

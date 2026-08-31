#!/usr/bin/env python3
"""Reproducible SDCC build for shine! keyboard."""

from __future__ import annotations
import argparse, hashlib, json, os, re, shutil, subprocess, sys
from pathlib import Path

ROOT=Path(__file__).resolve().parent
IDENTITY_FILE=ROOT/"config"/"usb-identity.json"
GENERATOR=ROOT/"tools"/"generate_sources.py"
BUILD=ROOT/"build"
REPORTS=ROOT/"reports"
GENERATED=[ROOT/"include"/"factory_default.inc",ROOT/"include"/"usb_identity.inc"]
SOURCES=["board.c","keyscan.c","dataflash.c","config_store.c","macro.c","keymap.c","shine_mode.c","keyboard.c","usb_descriptors.c","usb_device.c","app.c","protocol.c","main.c"]

def tool(name):
    found=shutil.which(name)
    if found:return found
    candidate=Path("C:/Program Files/SDCC/bin")/(name+".exe")
    if candidate.is_file():return str(candidate)
    raise SystemExit(f"Required tool not found: {name}")

def run(cmd,capture=False):
    print("+",subprocess.list2cmdline(cmd))
    return subprocess.run(cmd,cwd=BUILD,check=True,text=True,capture_output=capture,env=ENV)

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def to_bin(source,dest):
    mem={};upper=0
    for raw in source.read_text(encoding="ascii").splitlines():
        rec=bytes.fromhex(raw.strip()[1:])
        if sum(rec)&0xFF:raise ValueError("Intel HEX checksum failure")
        count,address,kind=rec[0],(rec[1]<<8)|rec[2],rec[3];data=rec[4:4+rec[0]]
        if kind==0:
            for i,b in enumerate(data):mem[upper+address+i]=b
        elif kind==1:break
        elif kind==4:upper=int.from_bytes(data,"big")<<16
    if not mem or min(mem)!=0:raise ValueError("firmware must begin at address zero")
    dest.write_bytes(bytes(mem.get(i,0xFF) for i in range(max(mem)+1)))

def parse_mem(path):
    text=path.read_text(encoding="utf-8",errors="replace")
    out={"raw_mem_file":str(path.relative_to(ROOT))}
    pats={"code_bytes":r"ROM/EPROM/FLASH\s+0x[0-9A-Fa-f]+\s+0x[0-9A-Fa-f]+\s+(\d+)","xram_bytes":r"EXTERNAL RAM\s+0x[0-9A-Fa-f]+\s+0x[0-9A-Fa-f]+\s+(\d+)","stack_bytes_available":r"Stack starts at:.*with\s+(\d+)\s+bytes available"}
    for k,p in pats.items():
        m=re.search(p,text)
        if m:out[k]=int(m.group(1))
    return out

def args():
    p=argparse.ArgumentParser();g=p.add_mutually_exclusive_group()
    g.add_argument("--prototype",action="store_true");g.add_argument("--production",action="store_true")
    p.add_argument("--clean",action="store_true");p.add_argument("--clean-only",action="store_true")
    return p.parse_args()

def load_identity(production, path=IDENTITY_FILE):
    identity=json.loads(Path(path).read_text(encoding="utf-8"))
    if identity.get("schema")!=1:raise SystemExit("unsupported USB identity schema")
    try:vid,pid=int(identity["vendor_id"],0),int(identity["product_id"],0)
    except (KeyError,TypeError,ValueError) as error:raise SystemExit("invalid production VID/PID in usb-identity.json") from error
    if not 0<=vid<=0xFFFF or not 0<=pid<=0xFFFF:raise SystemExit("production VID/PID must be 16-bit values")
    if not identity.get("manufacturer") or not identity.get("product"):raise SystemExit("USB manufacturer/product strings are required")
    if production:
        if identity.get("status")!="allocated":raise SystemExit("production USB identity is not allocated; edit config/usb-identity.json only after documented allocation")
        if not identity.get("allocation_evidence"):raise SystemExit("production USB identity requires allocation_evidence")
        if (vid,pid)==(0x1209,0x0001):raise SystemExit("pid.codes test identity 1209:0001 is forbidden for production")
    else:
        if identity.get("status")!="test-only-unallocated" or (vid,pid)!=(0x1209,0x0001):
            raise SystemExit("prototype build requires the documented TEST ONLY identity 1209:0001")
    return identity,vid,pid

def clean_outputs(remove_generated=False):
    for directory in (BUILD,REPORTS):
        if directory.exists():shutil.rmtree(directory)
    if remove_generated:
        for path in GENERATED:
            if path.exists():path.unlink()

def main():
    a=args()
    if a.clean_only:
        clean_outputs(remove_generated=True)
        return 0
    if not a.prototype and not a.production:raise SystemExit("select --prototype or --production")
    if a.prototype:
        identity,vid,pid=load_identity(False);kind="test-only-not-for-distribution"
    else:
        identity,vid,pid=load_identity(True);kind="production-allocated-identity"
    if a.clean:clean_outputs()
    subprocess.run([sys.executable,str(GENERATOR)],check=True)
    BUILD.mkdir(parents=True,exist_ok=True);REPORTS.mkdir(parents=True,exist_ok=True)
    for f in BUILD.iterdir():
        if f.is_file():f.unlink()
    sdcc,pack=tool("sdcc"),tool("packihx")
    global ENV;ENV=os.environ.copy();ENV["PATH"]=str(Path(sdcc).parent)+os.pathsep+ENV.get("PATH","")
    version=subprocess.run([sdcc,"--version"],check=True,text=True,capture_output=True).stdout.splitlines()[0]
    flags=["-mmcs51","--model-large","--std-sdcc11","--opt-code-size","--no-xinit-opt","--xram-loc","0x0100","--xram-size","0x0300","--code-size","0x3800","-I../include","-DF_CPU=24000000UL",f"-DUSB_VID=0x{vid:04X}",f"-DUSB_PID=0x{pid:04X}",f"-DBUILD_PROTOTYPE={1 if a.prototype else 0}"]
    objects=[]
    for src in SOURCES:
        obj=src[:-2]+".rel";run([sdcc,"-c",*flags,"../src/"+src,"-o",obj]);objects.append(obj)
    target="shine-programmable";run([sdcc,*objects,*flags,"-o",target+".ihx"])
    packed=run([pack,target+".ihx"],capture=True);hexp=BUILD/(target+".hex");hexp.write_text(packed.stdout,encoding="ascii",newline="\n")
    binp=BUILD/(target+".bin");to_bin(BUILD/(target+".ihx"),binp)
    binary=binp.read_bytes()
    for name,address in {"Timer2":0x2B,"USB":0x43}.items():
        if len(binary)<=address or binary[address]!=0x02:raise ValueError(f"missing {name} LJMP vector")
    if b"\x02\x38\x00" not in binary:raise ValueError("missing CH552 ROM bootloader LJMP 0x3800")
    memory=parse_mem(BUILD/(target+".mem"));memory["usb_dma_reserved_bytes"]=256;memory["xram_total_bytes"]=memory.get("xram_bytes",0)+256
    artifacts={p.name:{"bytes":p.stat().st_size,"sha256":sha(p)} for p in [BUILD/(target+".ihx"),hexp,binp,BUILD/(target+".map")]}
    report={"build_kind":kind,"distribution_warning":"TEST ONLY / NOT FOR DISTRIBUTION OR SALE" if a.prototype else None,"compiler":version,"target":"CH552T","firmware_version":"2.4.0","clock_hz":24000000,"usb_vid":f"0x{vid:04X}","usb_pid":f"0x{pid:04X}","usb_identity_status":identity.get("status"),"usb_identity_evidence":identity.get("allocation_evidence"),"usb_interfaces":2,"manufacturer":identity["manufacturer"],"product":identity["product"],"rom_bootloader_address":"0x3800","release_diagnostics":False,"memory":memory,"artifacts":artifacts}
    (REPORTS/"build-report.json").write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2,ensure_ascii=False));return 0

ENV=os.environ.copy()
if __name__=="__main__":raise SystemExit(main())

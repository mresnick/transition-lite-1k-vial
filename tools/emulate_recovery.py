#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Runs the keyboard's real bootloader and this firmware's start-up code (their actual machine code) with pretend
registers, and checks both recovery paths.
Needs: pip install unicorn, and the CURRENT.UF2 backup of your own keyboard (it holds the bootloader)
Usage: emulate_recovery.py firmware.uf2 CURRENT.UF2"""
import sys,struct
from unicorn import *; from unicorn.arm_const import *
def image(path):   # a UF2, or a raw dump of the flash
    d=open(path,"rb").read()
    return b"".join(d[i+32:i+288] for i in range(0,len(d),512)) if d[:4]==b"UF2\n" else d
app=image(sys.argv[1]); boot=image(sys.argv[2])[:0x4000]
def machine(ram=None,bkp=0,esc=False,stuck=False,appimg=app,entry="boot"):
    m=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
    m.mem_map(0x08000000,0x20000); m.mem_write(0x08000000,b"\xff"*0x20000); m.mem_write(0x08000000,boot); m.mem_write(0x08004000,appimg)
    m.mem_map(0x1FFFF000,0x1000); m.mem_map(0x20000000,0x5000); m.mem_map(0x40000000,0x30000); m.mem_map(0xE0000000,0x100000)
    if ram: m.mem_write(0x20000000,ram)
    m.mem_write(0x40006C0C,struct.pack("<I",bkp)); r={"end":"ran out","wdg":[]}
    def rd(m,t,a,n,v,_):
        if a==0x40021000: x=struct.unpack("<I",m.mem_read(a,4))[0]; x|=2; x=x|(1<<17) if x>>16&1 else x; x=x|(1<<25) if x>>24&1 else x; m.mem_write(a,struct.pack("<I",x))
        elif a==0x40021004: x=struct.unpack("<I",m.mem_read(a,4))[0]; m.mem_write(a,struct.pack("<I",x&~12|(x&3)<<2))
        elif a==0x40010C08:
            crh=struct.unpack("<I",m.mem_read(0x40010C04,4))[0]; odr=struct.unpack("<I",m.mem_read(0x40010C0C,4))[0]
            driven_low=(crh>>4&15)==2 and not odr>>9&1
            m.mem_write(a,struct.pack("<I",0 if stuck or (esc and driven_low) else 0x80))
    def wr(m,t,a,n,v,_):
        if a==0xE000ED0C and v&4: r["end"]="reset"; m.emu_stop()
        if 0x40003000<=a<0x40003010: r["wdg"].append((a&15,v))
        if 0x40005C00<=a<0x40006000 and r["where"]=="boot": r["end"]="update mode (USB started)"; m.emu_stop()
        if a==0x40022000 and r["where"]=="app": r["end"]="normal start"; m.emu_stop()
    def code(m,a,n,_):
        if a>=0x08004000 and r["where"]=="boot": r["end"]="jumped to app"; m.emu_stop()
    r["where"]=entry
    m.hook_add(UC_HOOK_MEM_READ,rd); m.hook_add(UC_HOOK_MEM_WRITE,wr)
    if entry=="boot": m.hook_add(UC_HOOK_CODE,code)
    b=0x08000000 if entry=="boot" else 0x08004000
    sp,pc=struct.unpack("<2I",m.mem_read(b,8)); m.reg_write(UC_ARM_REG_SP,sp)
    try: m.emu_start(pc|1,0,count=30_000_000)
    except UcError as e: r["end"]=f"fault {e} pc={m.reg_read(UC_ARM_REG_PC):#x}"
    r["ram"]=bytes(m.mem_read(0x20000000,0x5000)); r["bkp"]=struct.unpack("<I",m.mem_read(0x40006C0C,4))[0]&0xffff
    return r
ok=True
def check(name,got,want):
    global ok; g=got==want; ok&=g; print("PASS" if g else "FAIL",name,"->",got if g else f"{got}, wanted {want}")
check("bootloader, no request",machine()["end"],"jumped to app")
check("bootloader, app missing",machine(appimg=b"\xff"*256)["end"],"update mode (USB started)")
for name,kw,want,bkp in(("cold start",{}, "normal start",0xB601),("random register",{"bkp":0x1234},"normal start",0xB601),
  ("1 failed start",{"bkp":0xB601},"normal start",0xB602),("2 failed starts",{"bkp":0xB602},"normal start",0xB603),
  ("3 failed starts",{"bkp":0xB603},"reset",0xB600),("Esc held",{"esc":True},"reset",0xB600),("Esc pin stuck low",{"stuck":True},"normal start",0xB601)):
    r=machine(entry="app",**kw); check(name,(r["end"],hex(r["bkp"])),(want,hex(bkp)))
    if want=="reset":
        check("   then the real bootloader",machine(ram=r["ram"])["end"],"update mode (USB started)")
        check("   request is one-time",machine(ram=machine(ram=r["ram"])["ram"])["end"],"jumped to app")
    else: check("   watchdog started",r["wdg"],[(0,0xCCCC),(0,0x5555),(4,6),(8,1250),(0,0xAAAA)])
print("ALL PASS" if ok else "SOME FAILED")

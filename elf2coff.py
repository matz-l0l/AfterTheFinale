#!/usr/bin/env python3
# Fail-closed converter for freestanding GCC x86-64 objects used by this build.
import struct as S,sys
src,dst=sys.argv[1:];b=open(src,'rb').read();assert b[:6]==b'\x7fELF\x02\x01'
_,etype,emach,_,_,_,shoff,_,_,_,_,shent,shnum,shstr=S.unpack_from('<16sHHIQQQIHHHHHH',b);assert etype==1 and emach==62 and shent==64
sh=[S.unpack_from('<IIQQQQIIQQ',b,shoff+i*64) for i in range(shnum)]
def section(i):h=sh[i];return b[h[4]:h[4]+h[5]]
def cstr(d,o):return d[o:d.index(b'\0',o)]
names=[cstr(section(shstr),h[0]) for h in sh];keep=[i for i,h in enumerate(sh) if h[2]&2 and h[5] and h[1] in (1,8)];sectmap={old:new+1 for new,old in enumerate(keep)}
symtab=next(i for i,h in enumerate(sh) if h[1]==2);syms=[S.unpack_from('<IBBHQQ',section(symtab),i) for i in range(0,sh[symtab][5],24)];strings=bytearray(b'\0'*4)
def enc(s):
 if len(s)<=8:return s.ljust(8,b'\0')
 off=len(strings);strings.extend(s+b'\0');return S.pack('<II',0,off)
sm={};symbytes=bytearray();strtab=section(sh[symtab][6])
for i,(no,info,other,idx,val,size) in enumerate(syms):
 if i==0:continue
 typ=info&15;bind=info>>4
 if typ==4 or(idx not in sectmap and idx!=0):continue
 name=names[idx] if typ==3 else cstr(strtab,no)
 if not name:continue
 assert val<2**32 and bind in (0,1);sm[i]=len(symbytes)//18;symbytes+=S.pack('<8sIhHBB',enc(name),val,sectmap.get(idx,0),0x20 if typ==2 else 0,2 if bind else 3,0)
sections=[]
for i in keep:
 h=sh[i];nm=b'.rdata' if names[i]==b'.rodata' else names[i];assert len(nm)<=8;raw=bytearray(section(i)) if h[1]!=8 else bytearray();reloc=bytearray()
 for ri,rh in enumerate(sh):
  if rh[1]!=4 or rh[7]!=i:continue
  assert rh[6]==symtab and rh[9]==24 and h[1]!=8
  for at in range(0,rh[5],24):
   off,info,add=S.unpack_from('<QQq',section(ri),at);rid=info&0xffffffff;sidx=info>>32;assert sidx in sm and off<len(raw)
   if rid==1:kind=1;S.pack_into('<Q',raw,off,add%(1<<64))
   elif rid in (2,4):kind=4;S.pack_into('<i',raw,off,add+4)
   elif rid in (10,11):kind=2;S.pack_into('<I',raw,off,add%(1<<32))
   else:raise ValueError(f'Unsupported relocation {rid}')
   reloc+=S.pack('<IIH',off,sm[sidx],kind)
 flags=(0x20 if h[2]&4 else 0x80 if h[1]==8 else 0x40)|0x40000000
 if h[2]&4:flags|=0x20000000
 if h[2]&1:flags|=0x80000000
 align=h[8] or 1;assert align&(align-1)==0 and align<=8192;flags|=align.bit_length()<<20;sections.append((nm,h[5],raw,reloc,flags))
headsz=20+40*len(sections);body=bytearray();heads=bytearray()
for nm,size,raw,reloc,flags in sections:
 rp=headsz+len(body) if raw else 0;body+=raw;rlp=headsz+len(body) if reloc else 0;body+=reloc;assert len(reloc)//10<65536;heads+=S.pack('<8sIIIIIIHHI',nm.ljust(8,b'\0'),0,0,size,rp,rlp,0,len(reloc)//10,0,flags)
S.pack_into('<I',strings,0,len(strings));header=S.pack('<HHIIIHH',0x8664,len(sections),0,headsz+len(body),len(symbytes)//18,0,0);open(dst,'wb').write(header+heads+body+symbytes+strings)

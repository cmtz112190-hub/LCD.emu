# Makes src/gamedb_more.h and src/hmcs40_ops.h from the owner's Windows LCD.emu (app_index.html + games.json). usage: gendb.py <folder with both>
import json,re,sys,collections
S=sys.argv[1]; G=json.load(open(S+'/games.json',encoding='utf-8')); more=json.load(open(S+'/more.json')); old=open('src/gamedb.h',encoding='utf-8').read()
FIX=json.load(open('fixes.json'))   # chip, buttons and ground row after MAME's hh_sm510.cpp where the Windows version has them wrong
CO={'k':'Konami','c':'Coleco','n':'Nelsonic'}
RENAME={'taynyoke':'Secrets of the Ocean (Soviet Octopus)','kosmicmt':'Space Bridge (Soviet Fire)','vespovar':'Merry Cook (Soviet Chef)','topaliens':'Operation Aliens'}; LEAVE={'cpacmanr1'}   # the Elektronika games are Nintendo programs with other pictures: found by their program
out=['// Made by gendb.py from the Windows LCD.emu: Tiger, Konami, Tronica, Coleco, Nelsonic and Elektronika games.','#pragma once','#include "gamedb_types.h"','']; rows=[]; names=[]; comp=[]
q=lambda s:json.dumps(s,ensure_ascii=False)
def st(v):
    if v is None: return '{0,0}'
    if isinstance(v,str): return {'b':'{-1,1}','ba':'{-1,2}'}[v]
    if isinstance(v,list) and len(v)==2 and all(isinstance(x,int) for x in v): return '{%d,%d}'%tuple(v)
    raise Exception(v)
def name(g,d):
    if g in RENAME: return RENAME[g]
    n=re.sub(r'\s*\((Tiger LCD|handheld|Tronica|Nelsonic|Tiger, 1991 version)\)','',d['name']); n=n.replace('(Coleco Tabletop)','(Coleco)').replace(': ',' - '); return n
for g in more:
    if g in LEAVE: continue
    d=dict(G[g]); d.update(FIX.get(g,{})); f=d['files']; sha=lambda k:f[k]['sha1'] if k in f and 'sha1' in f[k] else ''
    c=re.sub(r' Electronics','',d['publisher']); c='Elektronika' if 'Elektronika' in c else c; names.append(g+'='+name(g,d)); comp.append(g+'='+c)
    pad=d.get('padMap',[]); act=d['actions']
    if c=='Coleco': pad=[p for p in pad if p[0]!=10]
    if c=='Nelsonic': pad=[[0,0,2],[1,0,4],[9,0,2],[3,0,4]]+[p for p in pad if p[0]>=12]   # A = the watch's MODE (fire), B = SET
    if c=='Elektronika':
        m=re.search(r'\{"(\w+)","[^"]*","[^"]*",(\d+),("\w+",.*?"%s".*)\},?\n'%sha('program'),old)
        if not m: print('no original for',g); continue
        r=m[0].strip().rstrip(','); src=re.findall(r'"([0-9a-f]{40})"',r); r=r.replace(src[-1],sha('svg')); r=re.sub(r'^\{"\w+","[^"]*","[^"]*",\d+','{"%s",%s,%s,%d'%(g,q(name(g,d)),q(d['name']),d['year']),r); r=re.sub(r'("%s",""),[^"]*?,"'%sha('svg'),r'\1,0,0,1,1,0,0,1,1,0,0,1,1,"',r); print(g,'from',m[1]); rows.append('  '+r); continue
    out.append('static const PadBind PAD_%s[]={%s};'%(g,','.join('{%d,%d,%d}'%tuple(p) for p in pad))); out.append('static const Action ACT_%s[]={%s};'%(g,','.join('{%s,%d,%d}'%(q(a['name']),a['row'],a['mask']) for a in act)))
    s=d.get('stick') or {}; s2=d.get('stick2') or {}; k=('left','right','up','down'); F=lambda *a:','.join('%g'%d.get(x,y) for x,y in a); n=lambda x,y: y if d.get(x) is None else d[x]
    rows.append('  {%s,%s,%s,%d,"%s",%d,%d,%d,0,"%s",%d,"%s","%s","",%s,0,0,1,1,%s,"%s",PAD_%s,%d,{%s},%d,{%s},ACT_%s,%d,0}'%(q(g),q(name(g,d)),q(d['name']),d['year'],d['mcu'],n('rMaskOption',-1),n('inpFixed',-1),n('lcdDecay',3),sha('program'),f['program']['size'],sha('melody'),sha('svg'),
        F(('svgOffsetX',0),('svgOffsetY',0),('svgScaleX',1),('svgScaleY',1)),F(('bgOffsetX',0),('bgOffsetY',0),('bgScaleX',1),('bgScaleY',1)),'#000000' if c=='Coleco' else d.get('bgColor',''),g,len(pad),','.join(st(s.get(x)) for x in k),1 if s2 else 0,','.join(st(s2.get(x)) for x in k),g,len(act)))
out+=['','static const GameDef GAMEDB_MORE[]={',',\n'.join(rows),'};']; open('src/gamedb_more.h','w',encoding='utf-8',newline='\n').write('\n'.join(out)+'\n')
open('names-more.txt','w',encoding='utf-8',newline='\n').write('\n'.join(names)+'\n'); open('companies.txt','w',encoding='utf-8',newline='\n').write('\n'.join(comp)+'\n'); print(len(rows),collections.Counter(x.split('=')[1] for x in comp))
a=[x.split('=',1)[1] for x in names]+[x.split('=',1)[1] for x in open('names-lcd.txt',encoding='utf-8').read().split('\n') if '=' in x and x.split('=')[0] not in {y.split('=')[0] for y in names}]; print('double names',[x for x,y in collections.Counter(a).items() if y>1]); print('; '.join(sorted(a[:len(names)])))
# the Coleco chip's instructions, out of the class HMCS40
L=open(S+'/app_index.html',encoding='utf-8').read(); c=L[L.index('class HMCS40 {'):]; c=c[c.index('  // ---- dispatch: mirrors'):c.index('// Berkeley PLA parser')]; c=c[:c.rindex('\n}\n')]
i=c.index('    // Unknown/illegal'); j=c.index('  }\n\n  // ---- opcodes'); c=c[:i]+c[j:]
c=re.sub(r'^  (dispatch)\(op\)',r'  void \1(int op)',c,flags=re.M); c=re.sub(r'^  (op_\w+)\(\)',r'  void \1()',c,flags=re.M); c=re.sub(r'(?<![\w.])this\.','',c); c=re.sub(r'\b(const|let) ','int ',c); c=c.replace('!==','!=').replace('===','==').replace('>>>','>>')
c=c.replace('int old = a;\n    a = ram[addr] & 0xF;\n    ram[addr] = old & 0xF;','int old = a;\n    a = ram[ramAddr(addr)] & 0xF;\n    ram[ramAddr(addr)] = old & 0xF;   // (through the mirror, as in MAME)')
assert '(through the mirror' in c; open('src/hmcs40_ops.h','w',encoding='utf-8',newline='\n').write('// Made by gendb.py: the instructions of the class HMCS40 in the Windows LCD.emu (after MAME\'s hmcs40, BSD-3-Clause, hap). Part of struct Hmcs40 in chips.h.\n'+c+'\n')

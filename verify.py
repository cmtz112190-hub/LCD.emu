import zipfile,re,glob,sys,collections
import numpy as np, xml.etree.ElementTree as ET
def mat(s):
    M=np.eye(3)
    for f,a in re.findall(r'(\w+)\(([^)]*)\)',s or ''):
        v=[float(x) for x in re.findall(r'-?\d*\.?\d+(?:e-?\d+)?',a)]; A=np.eye(3)
        if f=='translate': A[0,2]=v[0]; A[1,2]=v[1] if len(v)>1 else 0
        elif f=='matrix': A[:2]=np.array(v).reshape(3,2).T
        elif f=='scale': A[0,0]=v[0]; A[1,1]=v[-1]
        elif f=='rotate':
            q=np.radians(v[0]); R=np.array([[np.cos(q),-np.sin(q),0],[np.sin(q),np.cos(q),0],[0,0,1]]); P=np.eye(3); Q=np.eye(3)
            if len(v)>1: P[:2,2]=v[1:3]; Q[:2,2]=-np.array(v[1:3])
            A=P@R@Q
        else: raise Exception(f)
        M=M@A
    return M
segs=collections.defaultdict(dict)
for l in open(sys.argv[1]):
    p=l.split(); segs[p[1],int(p[2])][p[3]]=[float(x) for x in p[4:]]
aff=[]; bad=0; tot=0
for f in sorted(glob.glob('games/*.zip')):
    z=zipfile.ZipFile(f); g=f.replace('\\','/').split('/')[-1][:-4]
    sv=[n for n in z.namelist() if n.endswith('.svg')]; sv.sort(key=lambda n:('bottom' in n or 'right' in n)); inp=0
    for si,n in enumerate(sv):
        r=ET.fromstring(z.read(n)); pts=collections.defaultdict(list); names=set()
        def walk(e,M,cur):
            global_=None; M=M@mat(e.get('transform')); tag=e.tag.split('}')[-1] if isinstance(e.tag,str) else ''
            for c in e:
                if isinstance(c.tag,str) and c.tag.endswith('}title') and (c.text or '').strip():
                    cur=c.text.strip().split()[0]; 
                    if re.fullmatch(r'\d+\.a',cur): k=cur[:-2]; al[k]=al.get(k,11)+1; cur='1.%s.%d'%(k,al[k])
                    cur=re.sub(r'^(\d+)\.(\d+)$',lambda m:'%d.%s.%d'%(int(m[2])>>4,m[1],int(m[2])&15),cur)
                    if tag=='path': counts.append(1)
                    if tag not in('path','g'): print('holder',g,tag,cur)
            if tag in('rect','circle','ellipse','polygon') and cur: names.add(cur)
            if tag=='path' and cur and re.fullmatch(r'\d+\.\d+\.\d+',cur):
                names.add(cur); m=re.match(r'\s*[mM]\s*(-?[\d.]+(?:e-?\d+)?)[ ,]*(-?[\d.]+(?:e-?\d+)?)',e.get('d','')); 
                if m: pts[cur].append((M@np.array([float(m[1]),float(m[2]),1]))[:2])
            for c in e: walk(c,M,cur)
        counts=[]; al={}; walk(r,np.eye(3),None); inp+=len(counts); s=segs[g,si]
        if set(s)!=names: print(g,si,'differs: only file',sorted(names-set(s))[:6],'only game',sorted(set(s)-names)[:6])
        ks=[k for k in s if k in pts]
        if len(ks)<5: print('not compared',g,len(s)); continue
        a=np.array([np.mean(pts[k],0) for k in ks]); b=np.array([s[k] for k in ks])
        for it in range(2):   # box = a*k+c
            pass
        for ax in(0,1):
            A=np.c_[a[:,ax],np.ones(len(a))]; w=np.ones(len(a),bool)
            for _ in range(5): c=np.linalg.lstsq(A[w],b[w,ax],rcond=None)[0]; res=np.abs(A@c-b[:,ax])-b[:,ax+2]/2; w=res<max(np.percentile(res,80),.005)
            for i in np.where(res>.06)[0]: bad+=1; print('  far',g,si,ks[i],'xy'[ax],round(res[i],3))
        tot+=len(ks)
    if inp: aff.append(g)
print('parts',tot,'far',bad); print('AFFECTED',' '.join(aff))

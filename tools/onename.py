#!/usr/bin/env python3
"""onename.py LIST: gives an address that has several names one name, where the compiled bytes stay the same.

LIST has lines `alias <TAB> expression`. Every use of alias in src/game becomes the expression; a function that then
compiles differently keeps its aliases, and so do the functions that it calls when it has none itself (Watcom puts small
functions inside their callers). A declaration that nobody uses any more is removed. Ends with REFERENCE SAME, or
says that it could not. Commit or stash src/game first."""
import re,sys,subprocess
sys.path.insert(0,'tools'); import ww, fields as FD
G='src/game/globals.h'
def rd(p): return open(p,encoding='latin-1',newline='').read()
def wr(p,t): open(p,'w',encoding='latin-1',newline='').write(t)
pairs=[l.rstrip('\n').split('\t') for l in open(sys.argv[1]) if l.strip() and l[0]!='#']
files=ww.files(); orig={f:rd('src/game/'+f) for f in files}; g0=rd(G)
def pieces(t):
    # [name, text]: functions with what is before them
    out=[]; last=0
    for m in re.finditer(r'^(?:[\w]+[ \t]+)+\**(\w+)\([^;{]*\)\s*\n\{.*?^\}\n',t,re.M|re.S):
        out.append((None,t[last:m.start()])); out.append((m[1],m[0])); last=m.end()
    out.append((None,t[last:])); return out
P={f:pieces(t) for f,t in orig.items()}
off=set()     # (function, alias) left alone
def build():
    for f in files:
        o=''
        for name,x in P[f]:
            b=FD.blank(x)
            for a,e in pairs:
                if name is None and not re.search(r'^#define',x,re.M): continue
                if (name,a) in off or not re.search(r'\b%s\b'%a,b): continue
                for m in reversed(list(re.finditer(r'(?<![\w])%s\b'%a,b))): x=x[:m.start()]+e+x[m.end():]
                b=FD.blank(x)
            o+=x
        wr('src/game/'+f,o)
    wr(G,g0)
def used(a): return any(re.search(r'\b%s\b'%a,FD.blank(rd('src/game/'+f))) for f in files)
def run():
    r=subprocess.run('WCC_EMU=1 src/check.sh; python3 tools/wc/refcheck.py --all',shell=True,capture_output=True,text=True).stdout
    err=re.findall(r'(\d+)\): Error! (.*)',rd('.work/src/WCC.OUT')) if ' 0 errors' not in r else []
    return r,err
for it in range(14):
    build(); r,err=run()
    if err:
        lines=rd('.work/ww.c').split('\n') ; bad=set()
        for n,msg in err:
            k=int(n)-1
            while k and not re.match(r'\{',lines[k]): k-=1
            h=re.search(r'(\w+)\([^()]*\)?$',' '.join(lines[max(0,k-1):k])) or re.search(r'(\w+)\(',lines[k-1])
            print('error',msg,'in',h[1],':',lines[int(n)-1].strip()[:90]); bad.add(h[1])
    else:
        bad={m[1] for m in re.finditer(r'^\s+differs: [0-9a-f]{5} \w+\s+(\w+)_$',r,re.M)}
        d={m[1] for m in re.finditer(r'^(\w+)_ +\d+ bytes +differs from',r,re.M)}
        if d: bad=d
        if 'REFERENCE SAME' in r: print('SAME after',it+1); break
    new=set()
    for f in files:
        for name,x in P[f]:
            if name in bad:
                b=FD.blank(x); here=[a for a,_ in pairs if (name,a) not in off and re.search(r'\b%s\b'%a,b)]
                new|={(name,a) for a in here}
    print(it+1,'differ:',sorted(bad)[:12],'-> keep',len(new)); 
    if not new:
        # not in the function itself: one that it calls was put inside it
        body={name:FD.blank(x) for f in files for name,x in P[f] if name}
        seen=set(bad)
        for _ in range(3): seen|={c for s in list(seen) for c in re.findall(r'\b(\w+)\s*\(',body.get(s,'')) if c in body}
        new={(n,a) for n in seen for a,_ in pairs if (n,a) not in off and re.search(r'\b%s\b'%a,body.get(n,''))}
        print('  in what they call:',sorted(new)[:12])
    if not new: print(r[-1500:]); break
    off|=new
g=g0
for a,_ in pairs:
    if not used(a): g=re.sub(r'^extern [^;\n]*\b%s\b.*\n(#pragma aux %s .*\n)?'%(a,a),'',g,flags=re.M)
wr(G,g); r,_=run(); print([l for l in r.split('\n') if 'REFERENCE' in l]); print('kept:',sorted(off))

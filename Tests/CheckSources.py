"""Offline release and inventory check. Does not contact a service or run a model."""
import csv, hashlib, sys, re
from pathlib import Path, PurePosixPath
import collections

root=Path(__file__).resolve().parents[1]
def require(condition,label):
    if not condition:raise SystemExit('FAIL '+label)
def safe(name):
    path=PurePosixPath(name)
    require(bool(name) and not path.is_absolute() and path.as_posix()==name and '..' not in path.parts and not any(c in name for c in ':\\\r\n'), 'invalid path')
    f=root/name
    require(f.resolve().is_relative_to(root) and f.is_file() and not f.is_symlink(), 'missing '+name)
    return f
def rows(name):
    with safe(name).open('r',encoding='utf-8-sig',newline='') as stream:
        return list(csv.DictReader(stream))
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def check():
    checks={}
    for line in safe('SHA256SUMS.txt').read_text(encoding='ascii').splitlines():
        value,name=line.split('  ',1)
        require(name not in checks and re.fullmatch('[0-9a-f]{64}',value) and sha(safe(name))==value,'hash '+name)
        checks[name]=value
    table=rows('SOURCES.csv')
    catalog={r['path']:r for r in table}
    require(len(catalog)==len(table) and set(catalog)==set(checks)|{'SHA256SUMS.txt'},'inventory membership')
    for name,r in catalog.items():
        if name in ('SOURCES.csv','SHA256SUMS.txt'):
            require(r['sha256']=='','self reference')
        else:
            require(r['sha256']==checks[name],name+' hash crosscheck')
        require(all(r[k] for k in ['origin','method','ai_support','license','training','evaluation','adaptation']),name+' source')
        require(r['license']=='RIGHTS.md' and r['role'] in ('input','audit','rebuild'),name+' policy')
        if r['role']=='input':
            require(not name.endswith(('.umap','.uasset','.log')) and name.split('/')[0] in ('Starter','Reference','Task','Playtest','Tests','Evidence','Design.md','ENVIRONMENT.md','README.md'),name+' input scope')
    require(sum(r['role']=='rebuild' for r in table)==5,'generated asset count')
    for name in catalog:
        if name.endswith(('.umap','.uasset')):
            require(catalog[name]['role']=='rebuild' and safe(name).read_bytes()[:4]==bytes.fromhex('c1832a9e'), 'package '+name)
    for h in ('Scene.h','Layout.h','Raster.h'):
        require(checks['Starter/Source/BayLab/Sim/'+h]==checks['Reference/Source/BayLight/Sim/'+h],h+' source')
    art=rows('Evidence/Artwork.csv')
    require(len(art)==28 and {r['path'] for r in art}=={n for n in catalog if n.endswith('.png')},'artwork membership')
    for r in art:
        require(re.fullmatch('[a-fA-F0-9]{64}',r['supplied_bgra']) and r['supplied_bgra']==r['replayed_bgra'] and r['equal']=='True',r['path']+' saved render digest')
    return catalog
if __name__=='__main__':
    require(sys.argv[1:] in ([],['--list-inputs']),'usage: CheckSources.py [--list-inputs]')
    entries=check()
    if len(sys.argv)==2:
        for name,r in entries.items():
            if r['role']=='input':print(name)
    else:
        print('PASS inventory',len(entries),'files including manifest',dict(collections.Counter(r['role'] for r in entries.values())))
        print('PASS 28 recorded art comparisons, 5 generated assets, 3 shared code hashes')
        print('Use Tests/VerifyArt.ps1 to re-render the actual frames independently.')

"""Independent check of the real player's key samples against the frozen public trace."""
import csv, sys, pathlib, re
here=pathlib.Path(__file__).resolve().parent
root=here.parent
source=root
label=sys.argv[1] if len(sys.argv)>1 else 'Pilot'
if label not in ('Live','Pilot'):sys.exit('Usage: VerifyInput.py [Pilot|Live]')
log=source/'Reference/Saved/BayQA'/f'{label}.log'
if not log.is_file():sys.exit('FAIL missing UE log '+log.name)
lines=log.read_text(encoding='utf-8-sig',errors='replace').splitlines()
names=['Victory','TimeOnly','LightsOnly','Interrupt','Miss','Crash']
wanted=[0,3] if label=='Live' else [1,2,4,5,0,3]
with (source/'Evidence/trace.csv').open(encoding='utf-8-sig',newline='') as f:
    truth={(names.index(r['tape']),int(r['frame'])):r for r in csv.DictReader(f) if names.index(r['tape']) in wanted}
assert any('BAY_BEGIN project=BayLight world=Breakwater preset=1' in l for l in lines)
assert any('BAY_DRIVE_DONE pass=1' in l for l in lines)
if not __debug__:sys.exit('Run without -O')
faults=['NONE','REVERSE CROSSING','MISSED GATE','OUT OF ORDER','HIT BARRIER','TIME LIMIT','OVER PAR','LIGHTS MISSING','BOTH TARGETS MISSED','SKIPPED DISTANCE']
assert len(truth)==(5515 if label=='Pilot' else 2845),len(truth)
seen=set(); results=[]
for line in lines:
    assert 'BAY_INPUT_MISMATCH' not in line
    if 'BAY_DRIVE_END' in line:
        assert 'pass=1' in line
        results.append(int(re.search(r'id=(\d+)',line)[1]))
    if 'BAY_KEY ' not in line:continue
    values=dict(re.findall(r'(\w+)=([^ ]+)',line.split('BAY_KEY ')[1]))
    point=int(values['id']),int(values['frame'])
    assert point in truth,point
    assert point not in seen,point
    seen.add(point)
    ref=truth[point]
    assert faults.index(ref['fault'])==int(values['fault']),(point,'fault')
    for column in ('keys','stage','ticks','passed','lit','s1','s2','s3','s4','bank','bonus','mode'):
        assert ref[column]==values[column],(point,column,values[column],ref[column])
    for column in ('metres','offset','speed'):
        assert abs(float(ref[column])-float(values[column]))<.003,(point,column,values[column],ref[column])
assert len(seen)==len(truth),(len(seen),len(truth),list(set(truth)-seen)[:4])
assert results==wanted,results
print('PASS',label,'Breakwater PlayerController inputs and terminal states',results,'matched',len(seen),'samples')

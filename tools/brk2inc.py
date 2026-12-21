# Makes dsp/PresetsSP.inc from shared .brk programs (ids and defaults from /tmp/ids.txt, see tools/stress.cpp notes)
import re
ids=[]; dflt=[]
for l in open('/tmp/ids.txt'):
    p=l.split()
    if p[0]=='B0': break
    ids.append(p[1]); dflt.append(int(p[2]))
files=[('SP Deep Meridian','d322ca66-Stellar_Deep_Meridian.brk'),('SP D-Tuned Bass','b784260e-Stellar_d-tuned_bass.brk'),('SP ARP Meridian','afe45132-Stellar_ARP_Meridian.brk'),('SP Solar Thread','bce760ec-Stellar_Solar_Thread.brk')]
o=['/* SPDX-License-Identifier: MPL-2.0 */','/* Programs shared on the Discord by Da Bug (SP), whole: every parameter in the order of PARAMS (Params.cpp). */']
for name,fn in files:
    x=open('/mnt/user-data/uploads/'+fn).read()
    x=x[x.index('<BRKPROGRAM'):]
    at=dict(re.findall(r'\s([a-z0-9_]+)="([^"]*)"',x))
    assert at.get('version')=='2'
    unknown=[k for k in at if k not in ids and k not in('name','version','seq')]
    assert not unknown, unknown
    v=[int(at.get(k,d)) for k,d in zip(ids,dflt)]
    o.append('{"%s", {%s}},'%(name,','.join(map(str,v))))
open('dsp/PresetsSP.inc','w').write('\n'.join(o)+'\n')

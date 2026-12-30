import json,collections
p='/Users/ilg/.claude/projects/-Users-ilg-Work-rassiris/d5245b5e-4789-4c87-b6fb-800314f3df09.jsonl'
c=collections.Counter(); ids=set(); dup=0; n=0
for l in open(p):
    try: d=json.loads(l)
    except Exception: c['bad']+=1; continue
    n+=1
    m=d.get('message') or {}
    k=(d.get('type'),d.get('subtype'),bool(d.get('isMeta')),bool(d.get('isSidechain')),bool(d.get('isCompactSummary')))
    if d.get('uuid') in ids: dup+=1
    ids.add(d.get('uuid'))
    co=m.get('content') if isinstance(m,dict) else None
    ts=tuple(sorted({b.get('type') for b in co})) if isinstance(co,list) else type(co).__name__
    c[(k,ts)]+=1
    if d.get('type')=='user' and not d.get('isMeta') and (isinstance(co,str) or any(b.get('type')=='text' for b in co or [])):
        t=co if isinstance(co,str) else '\n'.join(b.get('text','') for b in co if b.get('type')=='text')
        print(n,d.get('timestamp'),d.get('isCompactSummary'),d.get('origin'),repr(t[:230]))
    if d.get('type') in('attachment','queue-operation'):
        a=d.get('attachment') or d
        if a.get('type') in ('queued_command','queue-operation') : print('  Q',n,d.get('timestamp'),repr(str({k:v for k,v in a.items() if k in('operation','content','prompt','commandMode','origin')})[:230]))
print(n,'dup',dup)
for k,v in c.most_common(): print(v,k)

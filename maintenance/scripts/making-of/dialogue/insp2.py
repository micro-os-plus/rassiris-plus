import json
p='/Users/ilg/.claude/projects/-Users-ilg-Work-rassiris/d5245b5e-4789-4c87-b6fb-800314f3df09.jsonl'
q={}
n=0; tot=0; cnt=0
for l in open(p):
    try: d=json.loads(l)
    except Exception: continue
    m=d.get('message') or {}
    co=m.get('content') if isinstance(m,dict) else None
    if isinstance(co,list):
        for b in co:
            if b.get('type')=='tool_use' and b['name'] in('AskUserQuestion','ExitPlanMode'):
                print('ASK',d['timestamp'],json.dumps(b['input'],ensure_ascii=False)[:1500]); q[b['id']]=1
            if b.get('type')=='tool_result' and b.get('tool_use_id') in q: print('ANS',str(b.get('content'))[:900])
            if d.get('type')=='assistant' and b.get('type')=='text': tot+=len(b['text']); cnt+=1
print(cnt,tot)

import json,re
from datetime import datetime
p='/Users/ilg/.claude/projects/-Users-ilg-Work-rassiris/d5245b5e-4789-4c87-b6fb-800314f3df09.jsonl'
out='/Users/ilg/Work/rassiris/THE-MAKING-OF.md'
ev=[]; seen=set(); asks={}
def clean(t):
    t=re.sub(r'<ide_opened_file>.*?</ide_opened_file>\s*','',t,flags=re.S)
    def sel(m):
        s=re.sub(r'\n*This may or may not be related to the current task\.\s*$','',m[1]).strip()
        h,_,b=s.partition(':\n')
        h=h.replace('/Users/ilg/Work/rassiris/','').replace('The user selected the','Selected in the editor:')
        b=b.strip()
        return f'_{h}_\n\n'+('```text\n'+b+'\n```\n\n' if b else '')
    t=re.sub(r'<ide_selection>(.*?)</ide_selection>\s*',sel,t,flags=re.S)
    return t.strip()
def ts(d): return datetime.fromisoformat(d['timestamp'].replace('Z','+00:00')).astimezone()
for l in open(p):
    try: d=json.loads(l)
    except Exception: continue
    if d.get('isSidechain') or d.get('isMeta') or d.get('isCompactSummary'): continue
    if d.get('uuid') and d['uuid'] in seen: continue
    seen.add(d.get('uuid'))
    ty=d.get('type')
    if ty=='attachment':
        a=d['attachment']
        if a.get('type')=='queued_command' and (a.get('origin') or {}).get('kind')=='human':
            pr=a['prompt']; t=pr if isinstance(pr,str) else '\n'.join(b.get('text','') for b in pr)
            when=dict(d); 
            if a.get('timestamp'): when['timestamp']=a['timestamp']
            ev.append(('User',ts(when),clean(t),True))
        continue
    if ty not in('user','assistant'): continue
    co=(d.get('message') or {}).get('content')
    if isinstance(co,str): co=[{'type':'text','text':co}]
    if ty=='user':
        for b in co:
            if b.get('type')=='tool_result' and b.get('tool_use_id') in asks:
                c=b['content']; c=c if isinstance(c,str) else ' '.join(x.get('text','') for x in c)
                qs=asks[b['tool_use_id']]; r=[]
                for q in qs:
                    m=re.search(re.escape('"'+q['question']+'"="')+r'(.*?)"(?:,|\.)',c)
                    r.append(f"- **{q['header']}**: {m[1] if m else c}")
                ev.append(('User',ts(d),'\n'.join(r),False))
        if (d.get('origin') or {}).get('kind') not in (None,'human'): continue
        t='\n'.join(b.get('text','') for b in co if b.get('type')=='text')
        if not t.strip(): continue
        if t.startswith('[Request interrupted'): ev.append(('User',ts(d),'_(interrupted Claude)_',False)); continue
        ev.append(('User',ts(d),clean(t),False))
    else:
        for b in co:
            if b.get('type')=='text' and b['text'].strip(): ev.append(('Claude',ts(d),b['text'].strip(),False))
            if b.get('type')=='tool_use' and b['name']=='AskUserQuestion':
                asks[b['id']]=b['input']['questions']; r=[]
                for q in b['input']['questions']:
                    r.append(f"**{q['header']}**: {q['question']}\n\n"+'\n'.join(f"- **{o['label']}**: {o['description']}" for o in q['options']))
                ev.append(('Claude',ts(d),'\n\n'.join(r),False))
i=max(k for k,e in enumerate(ev) if 'THE-MAKING-OF.md' in e[2] and e[0]=='User')
ev=ev[:i]
def demote(t):
    r=[];f=None
    for l in t.split('\n'):
        m=re.match(r'\s*(```+|~~~+)',l)
        if m:
            if f is None: f=m[1][:3]
            elif m[1][:3]==f: f=None
        elif f is None:
            m=re.match(r'(#{1,6}) (.*)',l)
            if m: l='#'*min(6,len(m[1])+2)+' '+m[2]
        r.append(l)
    assert f is None,t[:200]
    return '\n'.join(r)
L=['# The making of RASSIRIS++','','This is the dialogue between the user and Claude (Claude Code) in which the','project was written, from the first question to the renaming of the recognised','text of the book.','','The messages are complete and unedited, in their original order; those of the','user keep their spelling. The commands that Claude executed, their results,','its internal reasoning, the names of the files opened in the editor, and the','automatic summaries of the long conversation are not included. The hours are','local.','']
last=None;day=None
for who,t,x,q in ev:
    if t.date()!=day and not(q): day=t.date(); L+=[f'## {day.day} {day:%B %Y}',''];last=None
    if who!=last or who=='User':
        L+=[f'### {who}, {t:%H:%M}'+(' (while Claude was working)' if q else ''),'']
    L+=[demote(x),''];last=who
open(out,'w').write('\n'.join(L).rstrip()+'\n')
import collections
print('dups',[k[1][:80] for k,v in collections.Counter((e[0],e[2]) for e in ev).items() if v>1])
print(len(ev),sum(e[0]=='User' for e in ev),sum(e[0]=='Claude' for e in ev))
for e in ev:
    if e[0]=='User': print(e[1].strftime('%d %H:%M'),e[3],repr(e[2][:110]))

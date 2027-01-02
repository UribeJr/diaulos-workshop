"""Build the standalone editor's stock Gen II reference from the existing save editor data.
No ROM, artwork, network calls or save data. Runtime cups still override types and labels.
"""
import json, re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
source=(root/"src/port/save_editor/gen2data.h").read_text()
def array(name):
    return re.search(r"\b"+name+r"\[\d+\]\s*=\s*\{(.*?)\};",source,re.S)[1]
def strings(name):
    return [json.loads(x) for x in re.findall(r'"(?:[^"\\]|\\.)*"',array(name))]
def nums(name): return [int(x) for x in re.findall(r'\b\d+\b',array(name))]
def rows(name,n):
    return [nums for x in re.findall(r'\{([^{}]*)\}',array(name)) if len(nums:=[int(y) for y in x.split(',') if y.strip()])==n]
names,moves,items=map(strings,["SPECIES","MOVES","ITEMS"])
base=rows("BASE",9)
# BASE has an empty index zero; its actual entries are 1..251.
assert len(names)==len(moves)==252 and len(base)==251
types=[0,1,2,3,4,5,7,8,9,20,21,22,23,24,25,26,27]
chart=[[10]*17 for _ in types]
# Stock Gen II chart, not the optional rule variants in the running game.
labels=["normal","fighting","flying","poison","ground","rock","bug","ghost","steel","fire","water","grass","electric","psychic","ice","dragon","dark"]
def matchup(a,super_,resist,immune=""):
    for keys,value in [(super_,20),(resist,5),(immune,0)]:
        for b in keys.split(): chart[labels.index(a)][labels.index(b)]=value
matchup("normal","","rock steel","ghost")
matchup("fighting","normal rock steel ice dark","flying poison bug psychic","ghost")
matchup("flying","fighting bug grass","rock steel electric")
matchup("poison","grass","poison ground rock ghost","steel")
matchup("ground","poison rock steel fire electric","bug grass","flying")
matchup("rock","flying bug fire ice","fighting ground steel")
matchup("bug","grass psychic dark","fighting flying poison ghost steel fire")
matchup("ghost","ghost psychic","steel dark","normal")
matchup("steel","rock ice","steel fire water electric")
matchup("fire","bug steel grass ice","rock fire water dragon")
matchup("water","ground rock fire","water grass dragon")
matchup("grass","ground rock water","flying poison bug steel fire grass dragon")
matchup("electric","flying water","grass electric dragon","ground")
matchup("psychic","fighting poison","steel psychic","dark")
matchup("ice","flying ground grass dragon","steel fire water ice")
matchup("dragon","dragon","steel")
matchup("dark","ghost psychic","fighting steel dark")
dex=[[]]+[[names[i],types.index(b[6]),types.index(b[7]),b[:6]] for i,b in enumerate(base,1)]
meta=[[p,types.index(t) if t in types else -1,a,pp] for p,t,a,pp in rows("MOVE_DATA",4)]
learn=rows("LEARN",2); starts=nums("LEARN_START")
assert len(starts)==253 and len(meta)==252 and starts[-1]==len(learn)
# Only the starter set of held items from Diaulos' own FreeItem list is offered
# prior to first boot; actual game item choices are added locally on subsequent cups.
held=[""]*251
for i in [0x92,0x6d,0x03,0x52,0x49,0x77,0xae,0x54,0xad]: held[i]=items[i]
output={"dex":[1,dex,chart,0],"moves":moves,"items":held,"meta":meta,
        "learn":[[]]+[learn[starts[i]:starts[i+1]] for i in range(1,252)]}
p=root/"android/app/src/main/assets/workshop_catalog.json"
p.parent.mkdir(parents=True,exist_ok=True)
p.write_text(json.dumps(output,ensure_ascii=False,separators=(",",":"))+"\n")

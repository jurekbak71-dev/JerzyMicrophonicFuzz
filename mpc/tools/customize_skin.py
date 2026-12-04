import sys,json,copy
from pathlib import Path
sdk=Path(sys.argv[1]);sys.path.insert(0,str(sdk/'tools'))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
# Preserve ordered duplicate version keys required by the MPC.
def get(o,k):return next(v for a,v in o if a==k)
def put(o,k,v):
    for i,(a,b) in enumerate(o):
        if a==k:o[i]=(k,v);return
    o.append((k,v))
path=next((root/'build').glob('Jerzy Audio - VST - Microphonic Fuzz Rack MPC/Plugin Skins/TUI.json'))
data=json.loads(path.read_text(),object_pairs_hook=g.Obj)
page=get(data,'pageData')
defs=get(get(page,'componentDefinitions'),'localComponentDefinitions')
base={get(d,'key'):get(d,'value') for d in defs}
styles={'Fuzz Gain':'steel_large','Feedback':'steel_warm','Bias':'black_anodized','Gate':'brass_small','Tone':'steel_bright','Output':'steel_bright','Mix':'black_anodized','Mic Distance':'chrome_small','Mic Position':'chrome_small','Mic Movement':'black_small','Mic Sensitivity':'steel_warm','Low Pass':'chrome_small','High Pass':'chrome_small'}
for tab in get(page,'tabs'):
    c=get(tab,'componentDefinition')
    bg=get(c,'backgroundData')
    for key in ('focussed','unfocussed'):put(get(bg,key),'image','rack-background.png')
    children=get(c,'componentsData')
    for item in children:
        cd=get(item,'componentData');kind=get(cd,'type');name=get(cd,'name')
        if not kind.startswith('knob'):continue
        style=styles.get(name,'black_small')
        new=kind+'_'+style
        if new not in base:
            definition=copy.deepcopy(base[kind])
            for sub in get(definition,'componentsData'):
                d=get(sub,'componentData')
                if get(d,'type')=='Knob':put(get(d,'data'),'filmStrip',style+'.png')
            defs.append(g.obj(('key',new),('value',definition)));base[new]=definition
        put(cd,'type',new)
    if get(tab,'tabName')=='OUTPUT':
        for ch,x in [(0,80),(1,180)]:
            meter=g.obj(('version',3),('direction','Up'),('invert',False),('inactiveImage','meter_off.png'),('peakImage','meter_peak.png'),('rmsImage','meter_rms.png'),('peakHandle','Parameter '+str(34+ch)),('rmsHandle','Parameter '+str(36+ch)),('peakHoldHandle','Hold/Parameter '+str(34+ch)),('peakHoldSize',5),('peakHoldColour','ffffffff'))
            children.append(g.entry('Meter '+str(ch),'Meter',meter,f'{x} 220 36 200','No','Show','Always'))
            children.append(g.entry('Channel '+str(ch),'Label',g.label_data('Text','ffffffff',26,'left','L' if ch==0 else 'R'),f'{x} 435 70 35','No','Show','Always'))
        plot=g.obj(('version',1),('backgroundColour','ff16191d'),('lineColourStart','ffffa500'),('lineColourEnd','ffffa500'),('horizLineGradient',False),('lineWidth',2.0),('fillColourStart','00ffa500'),('fillColourEnd','00ffa500'),('horizFillGradient',False),('fillZero',0.5),('dataHandle','Parameter 38'),('dataMin',0.0),('dataMax',1.0),('drawHistory',True),('historyDirection','Left'),('historyTime',2.0),('historySkipFrames',1))
        children.append(g.entry('Output history','Plotter',plot,'300 220 860 200','No','Show','Always'))
        children.append(g.entry('History title','Label',g.label_data('Text','ffffffff',26,'left','OUTPUT HISTORY (UI RATE)'), '300 435 860 35','No','Show','Always'))
path.write_text(g.dump_json(data)+'\n')
print('Applied original per-control artwork, rack substrate and live meter/history bindings')

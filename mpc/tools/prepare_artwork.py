from pathlib import Path
import hashlib,json
from PIL import Image
root=Path(__file__).resolve().parents[2]
src=root/'assets/gui/rendered-v1'
lock=json.loads((root/'tools/gui-rendered-v1.lock.json').read_text())['files']
def load(name):
    p=src/name
    assert hashlib.sha256(p.read_bytes()).hexdigest()==lock[name]['sha256'],name
    im=Image.open(p).convert('RGBA')
    assert list(im.size)==lock[name]['size'],name
    return im
out=root/'mpc/assets';out.mkdir(parents=True,exist_ok=True)
for style in ('steel_large','steel_warm','black_anodized','steel_bright','chrome_small','black_small','brass_small'):
    body=load(style+'_body.png').resize((96,96),Image.Resampling.LANCZOS)
    index=load(style+'_index_128.png')
    strip=Image.new('RGBA',(77,77*128))
    for i in range(128):
        x=i%16*96;y=i//16*96
        frame=Image.alpha_composite(body,index.crop((x,y,x+96,y+96)))
        strip.paste(frame.resize((77,77),Image.Resampling.LANCZOS),(0,i*77))
    assert len({strip.crop((0,i*77,77,(i+1)*77)).tobytes() for i in range(128)})==128
    strip.save(out/(style+'.png'))
    if style=='steel_large':strip.save(out/'original-steel.png')
print('Seven original hash-locked knob styles converted')

# Use the actual rack substrate, without desktop labels at incompatible positions.
rack=load('rack_base.png').resize((1280,628),Image.Resampling.LANCZOS)
rack.save(out/'rack-background.png')
for name,col in [('meter_off',(28,31,35,255)),('meter_peak',(255,170,50,255)),('meter_rms',(85,195,120,255))]:
    Image.new('RGBA',(36,200),col).save(out/(name+'.png'))

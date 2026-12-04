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
body=load('steel_large_body.png').resize((96,96),Image.Resampling.LANCZOS)
index=load('steel_large_index_128.png')
strip=Image.new('RGBA',(77,77*128))
for i in range(128):
    x=i%16*96;y=i//16*96
    frame=Image.alpha_composite(body,index.crop((x,y,x+96,y+96)))
    strip.paste(frame.resize((77,77),Image.Resampling.LANCZOS),(0,i*77))
strip.save(out/'original-steel.png')
assert len({strip.crop((0,i*77,77,(i+1)*77)).tobytes() for i in range(128)})==128
print('Original locked artwork composed into 128 MPC frames')

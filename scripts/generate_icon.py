#!/usr/bin/env python3
"""Generate canonical ZC monogram icon resources (requires Pillow)."""
from pathlib import Path
from PIL import Image, ImageDraw
root=Path(__file__).resolve().parents[1]/'assets/icons'
root.mkdir(exist_ok=True)
im=Image.new('RGBA',(880,880))
d=ImageDraw.Draw(im)
def poly(points,color): d.polygon([(x*8,y*8) for x,y in points],fill=color)
d.rounded_rectangle((0,0,879,879),radius=80,fill='#191d19',outline='#424b3c',width=8)
poly([(8,12),(76,12),(76,26),(31,71),(70,71),(70,88),(8,88),(8,72),(53,29),(8,29)],'#d0d2b9')
d.line([(x*8,y*8) for x,y in [(49,12),(43,34),(52,38),(32,64),(42,67),(34,88)]],fill='#191d19',width=24)
poly([(64,12),(76,12),(76,26),(64,38),(53,33)],'#a94b38')
c=[(92,51),(71,51),(60,62),(60,89),(71,100),(92,100),(92,88),(77,88),(73,84),(73,67),(77,63),(92,63)]
poly(c,'#9eae71')
d.line([(x*8,y*8) for x,y in c+[c[0]]],fill='#191d19',width=12)
im=im.resize((1024,1024),Image.Resampling.LANCZOS)
im.resize((256,256),Image.Resampling.LANCZOS).save(root/'zomchess.png')
im.save(root/'zomchess.ico',sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
im.save(root/'zomchess.icns')

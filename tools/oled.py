"""Generate 128x64 OLED pages from the four local animal portraits."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
root=Path(__file__).resolve().parents[1]
art=Image.open(root/'preview.png')
preview=Image.new('1',(256,128))
def font(n):
    return ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial Bold.ttf',n)
with (root/'src/oled.bin').open('wb') as out:
    for n,name in enumerate(['Dog','Donkey','Goose','Sheep']):
        x,y=320*(n%2)+173,240*(n//2)+52
        pic=art.crop((x,y,x+120,y+120)).convert('L').resize((47,47))
        from PIL import ImageFilter, ImageChops
        edge=ImageChops.difference(pic.filter(ImageFilter.MaxFilter(3)),pic.filter(ImageFilter.MinFilter(3)))
        pic=ImageChops.lighter(pic.point(lambda v:255 if v<70 else 0),edge.point(lambda v:255 if v>42 else 0)).convert("1")
        for mixer in range(2):
            for play in range(2):
                for mute in range(2):
                    im=Image.new('1',(128,64))
                    im.paste(pic,(1,1))
                    d=ImageDraw.Draw(im)
                    d.text((50,0),name, font=font(17),fill=1)
                    d.text((51,23),'MUTED' if mute else 'VOLUME',font=font(10),fill=1)
                    d.line((2,48,125,48),fill=1)
                    label='-   UNMUTE   +' if mute else '-     MUTE     +'
                    if not mixer: label='<     PAUSE     >' if play else '<      PLAY      >'
                    d.text((64,56),label,anchor='mm',font=font(12),fill=1)
                    out.write(bytes(sum(im.getpixel((col,page*8+i))!=0 and 1<<i or 0 for i in range(8)) for page in range(8) for col in range(128)))
                    if not (play or mixer or mute):
                        for i in range(10):
                            d.rectangle((51+7*i,36,55+7*i,42),outline=1,fill=int(i<2))
                        preview.paste(im,(128*(n%2),64*(n//2)))
preview.resize((768,384),Image.Resampling.NEAREST).save(root/'oled-preview.png')
(root/'src/assets.S').touch()

#!/usr/bin/env python3
"""Create a four-grey bitmap clock font from a local, licensed GLECB.TTF.
Usage: py generate_gloucester.py GLECB.TTF output-folder
Requires Pillow. The original font is never copied into the output.
"""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageChops
PREFIX=['Klockan är ','Fem över ','Tio över ','Kvart över ','Tjugo över ','Fem i halv ','Halv ','Fem över halv ','Tjugo i ','Kvart i ','Tio i ','Fem i ']
HOURS=['ett','två','tre','fyra','fem','sex','sju','åtta','nio','tio','elva','tolv']
PHRASES=[p+h for p in PREFIX for h in HOURS]
CHARS=sorted(set(''.join(PHRASES)))
font_path=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
lo,hi=1,400
while lo<hi:
 mid=(lo+hi+1)//2
 f=ImageFont.truetype(str(font_path),mid)
 if max(f.getbbox(t)[2]-f.getbbox(t)[0] for t in PHRASES)<=760:lo=mid
 else:hi=mid-1
size=lo
font=ImageFont.truetype(str(font_path),size)
glyphs={};data=[]
for ch in CHARS:
 b=font.getbbox(ch,anchor='ls');im=Image.new('L',(max(1,b[2]-b[0]),max(1,b[3]-b[1])),255)
 ImageDraw.Draw(im).text((-b[0],-b[1]),ch,font=font,fill=0,anchor='ls')
 ink=ImageChops.invert(im).getbbox()
 if ink:
  im=im.crop(ink);left,top=b[0]+ink[0],b[1]+ink[1];w,h=im.size
  quant=[min(3,(v+42)//85) for v in im.tobytes()]
  runs=[]
  for v in quant:
   if runs and runs[-1][1]==v and runs[-1][0]<255:runs[-1][0]+=1
   else:runs.append([1,v])
  encoded=[v for pair in runs for v in pair]
  assert [v for n,v in runs for _ in range(n)]==quant
 else:left=top=w=h=0;encoded=[]
 glyphs[ch]=(ord(ch),left,top,w,h,round(font.getlength(ch)*64),len(data),len(encoded))
 data+=encoded
kern={}
for a in CHARS:
 for b in CHARS:
  value=round((font.getlength(a+b)-font.getlength(a)-font.getlength(b))*64)
  if value:kern[(a,b)]=value

def layout(text):
 pen=0;last=None;items=[]
 for ch in text:
  if last:pen+=kern.get((last,ch),0)
  g=glyphs[ch];items.append((g,(pen+32)//64+g[1]));pen+=g[5];last=ch
 ink=[(x,x+g[3]) for g,x in items if g[3]]
 left=min(x[0] for x in ink);right=max(x[1] for x in ink)
 return left,right,items

def raster(text):
 left,right,items=layout(text)
 im=Image.new('L',(800,160),255)
 for g,x in items:
  code,bx,by,w,h,advance,offset,length=g
  values=[]
  for i in range(offset,offset+length,2):values.extend([data[i+1]*85]*data[i])
  if w:im.paste(Image.frombytes('L',(w,h),bytes(values)),(20+x-left,120+by))
 return im
widths={t:layout(t)[1]-layout(t)[0] for t in PHRASES}
assert max(widths.values())<=760
header='''#pragma once
#include <Arduino.h>
#include <bb_epaper.h>
#include <stdint.h>
#include <limits.h>
// Gloucester MT Extra Condensed Regular; bitmap subset for Swedish clock phrases.
// Generated from user's local GLECB.TTF. No original OpenType/TrueType data.
// 4 greys, fixed pixel size; RLE count/grey pairs. No period glyph.
struct GloucesterGlyph {uint16_t code;int16_t left,top;uint16_t width,height;int16_t advance64;uint32_t offset,size;};
struct GloucesterKern {uint16_t first,second;int16_t delta64;};
'''
header+=f'static constexpr int GLOUCESTER_CLOCK_PIXELS={size};\n'
header+='static const uint8_t GLOUCESTER_PIXELS[] PROGMEM={\n'+'\n'.join(','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32))+'\n};\n'
header+='static const GloucesterGlyph GLOUCESTER_GLYPHS[]={\n'+',\n'.join('{'+','.join(map(str,glyphs[ch]))+'}' for ch in CHARS)+'\n};\n'
# Sentinel keeps the table valid even for a font without kerning.
header+='static const GloucesterKern GLOUCESTER_KERN[]={\n{0,0,0},\n'+',\n'.join('{'+str(ord(a))+','+str(ord(b))+','+str(v)+'}' for (a,b),v in kern.items())+'\n};\n'
header+='''static uint16_t gloucesterNext(const char*& p){
 uint8_t c=uint8_t(*p++);if(c<128)return c;
 if((c&0xe0)==0xc0 && *p){uint8_t d=uint8_t(*p++);return ((c&31)<<6)|(d&63);}return 0xffff;
}
static const GloucesterGlyph* gloucesterGlyph(uint16_t code){
 for(const auto& g:GLOUCESTER_GLYPHS)if(g.code==code)return &g;return nullptr;
}
static int gloucesterKerning(uint16_t a,uint16_t b){
 for(const auto& k:GLOUCESTER_KERN)if(k.first==a && k.second==b)return k.delta64;return 0;
}
static int gloucesterClockWidth(const char* text,int* leftBearing=nullptr){
 int pen=0,left=INT_MAX,right=INT_MIN;uint16_t prev=0;
 while(*text){uint16_t code=gloucesterNext(text);const auto* g=gloucesterGlyph(code);if(!g)continue;
 pen+=gloucesterKerning(prev,code);int x=(pen+32)/64+g->left;
 if(g->width){if(x<left)left=x;if(x+g->width>right)right=x+g->width;}pen+=g->advance64;prev=code;}
 if(left==INT_MAX){if(leftBearing)*leftBearing=0;return 0;}
 if(leftBearing)*leftBearing=left;return right-left;
}
// Caller clears the text band first. x is the leftmost visible ink pixel.
static void drawGloucesterClock(BBEPAPER& display,const char* text,int x=20,int baseline=432){
 int left=0;gloucesterClockWidth(text,&left);int pen=0;uint16_t prev=0;
 while(*text){uint16_t code=gloucesterNext(text);const auto* g=gloucesterGlyph(code);if(!g)continue;
 pen+=gloucesterKerning(prev,code);int gx=x+(pen+32)/64+g->left-left;uint32_t pixel=0;
 for(uint32_t i=0;i+1<g->size;i+=2){uint8_t count=pgm_read_byte(GLOUCESTER_PIXELS+g->offset+i);
 uint8_t grey=pgm_read_byte(GLOUCESTER_PIXELS+g->offset+i+1);
 for(int n=0;n<count;n++,pixel++)if(grey!=3 && g->width){
 int px=gx+pixel%g->width,py=baseline+g->top+pixel/g->width;
 if(px>=0 && px<800 && py>=0 && py<480)display.drawPixel(px,py,grey);}}
 pen+=g->advance64;prev=code;}
}
'''
(out/'gloucester_clock.h').write_text(header)
contact=Image.new('L',(800,540),255);d=ImageDraw.Draw(contact)
try:label=ImageFont.truetype('arial.ttf',15)
except OSError:label=ImageFont.load_default(size=15)
for i,t in enumerate(['Fem över halv tolv','Fem över halv elva','Klockan är sex']):
 y=i*180;d.text((20,y+8),f'{t}  ·  {widths[t]} px',font=label,fill=85)
 contact.paste(raster(t),(0,y+25))
contact.save(out/'Gloucester-klocktext.png')
raster('Fem över halv tolv').save(out/'Fem-over-halv-tolv.png')
(out/'measurements.json').write_text(json.dumps(dict(pixel_size=size,max_width=max(widths.values()),widest=max(widths,key=widths.get),top=min(g[2] for g in glyphs.values()),bottom=max(g[2]+g[4] for g in glyphs.values()),glyph_count=len(glyphs),rle_bytes=len(data),widths=widths),ensure_ascii=False,indent=2))
print(json.dumps(dict(size=size,max_width=max(widths.values()),tolv_width=widths['Fem över halv tolv'],glyphs=len(glyphs),rle_bytes=len(data),kerning_pairs=len(kern))))

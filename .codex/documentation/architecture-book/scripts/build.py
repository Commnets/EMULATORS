from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch04.docx')
d.styles['toc 1'].paragraph_format.space_before=Pt(9)
d.styles['toc 1'].paragraph_format.space_after=Pt(7)
def element(tag,**attrs):
    e=OxmlElement('w:'+tag)
    for k,v in attrs.items(): e.set(qn('w:'+k),str(v))
    return e
def outline(p,n):
    p._p.get_or_add_pPr().append(element('outlineLvl',val=n))
def field(p,code):
    r=p.add_run()._r
    r.append(element('fldChar',fldCharType='begin'))
    e=element('instrText')
    e.text=' '+code+' '
    r.append(e)
    r.append(element('fldChar',fldCharType='separate'))
    r.append(element('fldChar',fldCharType='end'))
def para(s):
    p=d.add_paragraph(s)
    f=p.paragraph_format
    f.space_after=Pt(7)
    f.line_spacing=1.08
    f.widow_control=True
    return p
def chapter(title):
    p=d.add_paragraph(title,'Title')
    p.paragraph_format.page_break_before=True
    outline(p,0)
def divider(num,name):
    if 'Part' not in d.styles:
        st=d.styles.add_style('Part',WD_STYLE_TYPE.PARAGRAPH)
        st.base_style=d.styles['Title']
        st.paragraph_format.alignment=Align.RIGHT
        st.font.size=Pt(56)
    p=d.add_paragraph(style='Part')
    p.paragraph_format.page_break_before=True
    p.paragraph_format.keep_together=True
    p.paragraph_format.keep_with_next=False
    outline(p,0)
    p.add_run('Part '+num+'\n')
    p.add_run(name).font.size=Pt(25)
def caption(label,text):
    p=d.add_paragraph()
    p.paragraph_format.keep_with_next=True
    p.paragraph_format.space_after=Pt(3)
    p.add_run(label+' ').bold=True
    field(p,'SEQ '+label)
    p.add_run('    '+text).italic=True
    for r in p.runs:
        r.font.size=Pt(10)
        r.font.color.rgb=RGBColor.from_string('385623')
def gap():
    p=d.add_paragraph()
    p.paragraph_format.line_spacing=Pt(6)
    p.paragraph_format.space_after=Pt(0)
def grid(line):
    name,*rows=line.split('|')
    caption('Table',name)
    t=d.add_table(len(rows),3)
    t.autofit=False
    for col,w in zip(t.columns,[3.9,3.8,7.2]): col.width=Cm(w)
    for i,row in enumerate(rows):
        for j,(cell,s) in enumerate(zip(t.rows[i].cells,row.split('¦'))):
            cell.width=t.columns[j].width
            cell._tc.get_or_add_tcPr().append(element('shd',fill='24496B' if not i else ('EAF0F5' if i%2 else 'F5F8FA')))
            p=cell.paragraphs[0]
            p.paragraph_format.space_before=p.paragraph_format.space_after=Pt(3)
            p.paragraph_format.keep_with_next=i<len(rows)-1
            r=p.add_run(s)
            r.font.size=Pt(9 if name.startswith('Which project') else 10)
            if not i:
                r.bold=True
                r.font.color.rgb=RGBColor.from_string('FFFFFF')
    gap()
def hardware_figure(kind):
    from PIL import Image,ImageDraw,ImageFont
    from io import BytesIO
    name,alt,h={
      'bits':('Three set bits in control byte $31','Bits 5, 4 and 0 contribute 32, 16 and 1.',291),
      'index':('Byte order and bit positions in a UBytes pair','Byte zero holds bits 15 to 8. Byte one holds bits 7 to 0.',304),
      'order':('Reading a little-endian operand','In memory 20 precedes D0. The value is D020.',370),
      'shift':('A left shift with carry in and carry out','The high bit of 81 leaves as carry and a one enters at the right, giving 03.',348),
      'block':('Five occupied locations and the exclusive end address','Bytes A9 02 8D 20 D0 occupy C000 through C004. C005 is outside the block.',283)
    }[kind]


    im=Image.new('RGB',(1500,h),'white')
    g=ImageDraw.Draw(im)
    navy,blue,green='#183D5B','#275784','#385623'
    def label(x,y,s,c=navy,n=39,b=False):
        g.text((x,y),s,font=ImageFont.truetype('C:/Windows/Fonts/calibri'+('b' if b else '')+'.ttf',n),anchor='mm',fill=c)
    def box(x,y,w,s,primary=False):
        g.rectangle((x-w,y-45,x+w,y+45),fill=navy if primary else '#EFF5FA',outline=navy,width=4)
        label(x,y,s,'white' if primary else navy,38,True)
    def arrow(x,y,x2,y2):
        import math
        a=math.atan2(y2-y,x2-x)
        g.line((x,y,x2,y2),green,5)
        g.polygon([(x2,y2)]+[(x2-28*math.cos(a+i),y2-28*math.sin(a+i)) for i in [-.48,.48]],fill=green)
    if kind=='bits':
        for i,v in enumerate('00110001'):
            x=292+i*156
            label(x,48,str(7-i))
            box(x,143,74,v,v=='1')
            label(x,236,str(1<<(7-i)),green if v=='1' else navy,40,v=='1')
        for s,y in zip(['Bit','Value','Weight'],[48,143,236]):label(101,y,s,navy,40,True)
    elif kind=='index':
        for i,v in enumerate('1101000000100000'):
            x=65+i*90+(20 if i>=8 else 0)
            label(x,141,str(15-i),navy,34)
            box(x,226,43,v,i in (0,10))
        for x,s in [(380,'pair[0]     $D0'),(1120,'pair[1]     $20')]:
            box(x,53,357,s,True)
    elif kind=='order':
        for i,(address,byte,weight) in enumerate([('$C003','$20','× 1'),('$C004','$D0','× 256')]):
            y=92+186*i
            label(123,y,address,navy,43,True)
            box(406,y,132,byte,True)
            label(675,y,weight,green,44,True)
            arrow(790,y,928,y)
            box(1065,y,132,['$0020','$D000'][i])
        label(1065,185,'+',navy,52,True)
        box(1352,185,142,'$D020',True)
    elif kind=='shift':
        for i in range(8):
            x=253+i*142
            box(x,65,66,'10000001'[i],i==0)
            box(x,280,66,'00000011'[i],i==7)
            if i>0:arrow(x,113,x-142,230)
        arrow(253,113,89,222)
        arrow(1410,118,1247,232)
        label(90,278,'C = 1',green,43,True)
        label(1407,65,'C = 1',green,43,True)
    elif kind=='block':
        for i,v in enumerate(['A9','02','8D','20','D0','End']):
            x=130+i*248
            label(x,57,f'${0xc000+i:04X}',navy,42)
            box(x,155,118,v,i<5)
        g.line((12,225,1239,225),green,6)
        label(620,256,'5 bytes',green,38,True)


    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',name)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)



for line in (src/'chapter-05.txt').read_text(encoding='utf-8-sig').splitlines():
    if not line: continue
    tag=line[0]
    if line.startswith('# '): chapter(line[2:])
    elif tag=='!' or line.startswith('## '):
        p=d.add_paragraph(line.lstrip('!# '),'Essay Section')
        p.paragraph_format.page_break_before=tag=='!'
        outline(p,1)
    elif tag=='+':
        p=para('')
        p.paragraph_format.keep_with_next=True
        r=p.add_run(line[1:])
        r.bold=True
        r.font.color.rgb=RGBColor.from_string('385623')
        r.font.size=Pt(13)
    elif tag=='%':
        hardware_figure(line[1:])
    elif tag=='@': grid(line[1:])
    elif tag=='~':
        name,*code=line[1:].split('|')
        caption('Listing',name)
        p=d.add_paragraph()
        p.paragraph_format.space_after=Pt(0)
        p.paragraph_format.keep_together=True
        p._p.get_or_add_pPr().append(element('shd',fill='EFF4EA'))
        r=p.add_run('\n'.join(code))
        r.font.name="Consolas"
        if name.startswith("Example Program"): p._p.get_or_add_pPr().find(qn("w:shd")).set(qn("w:fill"),"EBF2F9")
        r.font.size=Pt(9 if max(map(len,code))>62 else 11)
        gap()
    else: para(line)

d.save(sys.argv[1])

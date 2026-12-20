from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch03.docx')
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
    for col,w in zip(t.columns,[3.5,4.0,7.4]): col.width=Cm(w)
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
      'map':('Responsibilities in a running emulator','An application drives an emulator which uses the assembler and controls a computer built from CPU, memory, chips and I/O.',520),
      'classes':('Two hierarchies and one creation dependency','C64Emulator specialises the Commodore emulator and creates a Commodore64 computer.',510),
      'assembly':('Two destinations for an assembled program','Source becomes ByteCode, from which the emulator transfers blocks to memory and actions to the computer.',312),
      'loops':('Three callers of the same operation','The standalone loop, local console and Qt slice all call Emulator::runCycle().',348)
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
    if kind=='map':
        for y,s in [(55,'Application   /   console   /   Qt'),(190,'Emulator'),(325,'Computer'),(460,'CPU      Memory      Chips      I/O')]:
            box(510,y,485,s,y in (55,325))
            if y!=460:arrow(510,y+45,510,y+90)
        box(1310,190,180,'Assembler')
        arrow(995,190,1130,190)
    elif kind=='classes':
        for x,titles in [(325,('MCHEmul::Emulator','COMMODORE::Emulator','C64::C64Emulator')),(1175,('MCHEmul::Computer','COMMODORE::Computer','C64::Commodore64'))]:
            for y,s in zip([60,250,440],titles):
                box(x,y,278,s,y==440)
                if y==440:continue
                g.line((x,y+82,x,y+145),navy,5)
                g.polygon([(x,y+45),(x-22,y+83),(x+22,y+83)],fill='white',outline=navy,width=5)
        for x in range(604,888,31):g.line((x,440,x+19,440),green,5)
        g.line([(866,425),(896,440),(866,455)],green,5)
        label(750,390,'«create»',green)
    elif kind=='assembly':
        box(159,157,150,'Source file')
        arrow(309,157,540,157)
        label(421,106,'compile()',green,35)
        box(708,157,168,'ByteCode',True)
        for y,s in [(65,'Blocks to memory'),(249,'Actions to computer')]:
            arrow(876,157,1060,y)
            box(1276,y,215,s)
    else:
        for x,s in [(245,'Emulator::run()'),(750,'Local console'),(1255,'Qt emulation slice')]:
            box(x,62,228,s)
            arrow(x,108,750+(x-750)*.41,229)
        box(750,275,330,'Emulator::runCycle()',True)


    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',name)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)


divider('II','The Architecture of the Framework')
for line in (src/'chapter-04.txt').read_text(encoding='utf-8-sig').splitlines():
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
        r.font.name='Consolas'
        r.font.size=Pt(9 if max(map(len,code))>62 else 11)
        gap()
    else: para(line)

d.save(sys.argv[1])

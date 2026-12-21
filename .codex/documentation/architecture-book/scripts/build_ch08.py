from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch07.docx')
d.styles['toc 2'].paragraph_format.line_spacing=Pt(14.5)
d.styles['toc 1'].paragraph_format.space_before=Pt(8)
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
figures=[]
def caption(label,text):
    p=d.add_paragraph()
    p.paragraph_format.keep_with_next=True
    p.paragraph_format.space_after=Pt(3)
    p.add_run(label+' ').bold=True
    key='Ch08'+label+str(len(d.paragraphs))
    num=30000+len(d.paragraphs)
    p._p.append(element('bookmarkStart',id=num,name=key))
    field(p,'SEQ '+label)
    p._p.append(element('bookmarkEnd',id=num))
    if label=='Illustration': figures.append(key)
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
    for col,w in zip(t.columns,[4.1,4.0,6.8]): col.width=Cm(w)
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
    figure_title,alt,h={
      'classes':('Two class hierarchies and one machine reference','C64Emulator and Commodore64 inherit through COMMODORE. Emulator holds a reference to Computer.',440),
      'cycle':('Selected calls in Emulator::runCycle(), in execution order','The emulator processes messages, calls the computer and I/O steps, then performs additional work.',532),
      'states':('Control flow for a pause, a continuation and an exit request','Stop and continue switch CPU status within the loop. Exit leads to the restart decision.',323)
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
    if kind=='classes':
        for x,names in [(305,['MCHEmul::Emulator','COMMODORE::Emulator','C64::C64Emulator']),(1195,['MCHEmul::Computer','COMMODORE::Computer','C64::Commodore64'])]:
            for j,name in enumerate(names):
                y=60+158*j
                box(x,y,282,name,j==2)
                if j:
                    g.line((x,y-45,x,y-85),navy,4)
                    g.polygon([(x,y-113),(x-18,y-80),(x+18,y-80)],fill='white',outline=navy,width=4)
        g.line((588,65,913,65),green,4)
        g.line([(888,51),(913,65),(888,79)],green,4)
        label(750,106,'_computer',green,36,True)
        label(864,32,'0..1',navy,33)
    elif kind=='cycle':
        for x,name,w in [(206,'Messages',190),(750,'Emulator',186),(1294,'Computer',190)]:
            box(x,54,w,name,True)
            for y in range(100,509,22):g.line((x,y,x,y+12),navy,3)
        for y,x,name in [(195,206,'processMessagesOn (…)'),(297,1294,'runComputerCycle (a)'),(396,1294,'runIOCycle ()')]:
            arrow(750,y,x,y)
            label((750+x)//2,y-46,name,navy,36,True)
        g.line([(750,439),(874,439),(874,499)],green,5)
        arrow(874,499,750,499)
        label(479,466,'additionalRunCycle ()',navy,37,True)
    else:
        box(212,113,196,'Running',True)
        box(1288,113,196,'Stopped',True)
        arrow(409,84,1091,84)
        arrow(1091,144,409,144)
        label(750,39,'Stop',green,37,True)
        label(750,183,'Continue',green,37,True)
        box(750,265,280,'Restart pending?')
        for x,z in [(212,470),(1288,1030)]:
            g.line((x,158,x,265),green,5)
            arrow(x,265,z,265)
            label((x+z)//2,225,'Exit',navy,35,True)
    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',figure_title)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)



for line in (src/'chapter-08.txt').read_text(encoding='utf-8-sig').splitlines():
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
        r.font.size=Pt(8.35 if max(map(len,code))>84 else 9 if len(code)>5 or max(map(len,code))>62 else 11)
        gap()
    elif '{fig}' in line:
        left,right=line.split('{fig}')
        p=para(left)
        field(p,'REF '+figures[-1]+' '+chr(92)+'h')
        p.add_run(right)
    else: para(line)

d.save(sys.argv[1])



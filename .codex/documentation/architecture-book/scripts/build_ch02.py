from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch01.docx')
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
    for col,w in zip(t.columns,[2.55,4.8,7.55]): col.width=Cm(w)
    for i,row in enumerate(rows):
        for j,(cell,s) in enumerate(zip(t.rows[i].cells,row.split('¦'))):
            cell.width=t.columns[j].width
            cell._tc.get_or_add_tcPr().append(element('shd',fill='24496B' if not i else ('EAF0F5' if i%2 else 'F5F8FA')))
            p=cell.paragraphs[0]
            p.paragraph_format.space_before=p.paragraph_format.space_after=Pt(3)
            p.paragraph_format.keep_with_next=i<len(rows)-1
            r=p.add_run(s)
            r.font.size=Pt(10)
            if not i:
                r.bold=True
                r.font.color.rgb=RGBColor.from_string('FFFFFF')
    gap()
def hardware_figure(kind):
    from PIL import Image,ImageDraw,ImageFont
    from io import BytesIO
    name,alt,h={
      'network':('From an external pulse to a change of colour','CNT advances Timer A. The CPU polls the status flag and writes to the VIC-II.',335),
      'wave':('Six observations of CNT','The signal rises at 2 and 5, remains high at 3 and 6, and falls at 4.',415),
      'state':('Timer A in continuous mode','Start and stop change state. Only a stopped timer loads its count on a high-byte write.',386)
    }[kind]
    im=Image.new('RGB',(1500,h),'white')
    g=ImageDraw.Draw(im)
    navy,blue,green='#183D5B','#275784','#385623'
    def label(x,y,s,c=navy,n=39,b=False):
        g.text((x,y),s,font=ImageFont.truetype('C:/Windows/Fonts/calibri'+('b' if b else '')+'.ttf',n),anchor='mm',fill=c)
    def arrow(a,y,b,c=navy):
        t=26 if b>a else -26
        g.line((a,y,b,y),c,5)
        g.polygon([(b,y),(b-t,y-14),(b-t,y+14)],fill=c)
    if kind=='network':
        for x,s,z in [(145,'CNT','Input'),(545,'Timer A','CIA 1'),(955,'6510','CPU'),(1355,'VIC-II','Video')]:
            g.rounded_rectangle((x-140,94,x+140,240),16,fill=navy)
            label(x,140,s,'white',44,True)
            label(x,194,z,'white',36)
        for x,s in [(345,'Rising edge'),(750,'Status bit'),(1155,'Colour write')]:
            label(x,46,s)
            arrow(x-60,144,x+60)
        arrow(815,202,685,green)
        label(750,290,'Read request',green)
    elif kind=='wave':
        for i,v in enumerate(['Low','Rise','High','Fall','Rise','High']):
            x=245+i*220
            g.line((x,78,x,313),'#D3DFE8',3)
            label(x,38,str(i+1),blue,40,True)
            label(x,367,v,green if v=='Rise' else navy,40,True)
        label(57,115,'1')
        label(57,274,'0')
        g.line([(135,274),(355,274),(355,115),(795,115),(795,274),(1015,274),(1015,115),(1450,115)],navy,9)
        for x in (355,1015):
            g.line((x,274,x,115),green,10)
            g.polygon([(x,153),(x-22,195),(x+22,195)],fill=green)
    else:
        for x,s,t in [(325,'Stopped','Update latch and load count'),(1175,'Running','Update latch only')]:
            g.rounded_rectangle((x-312,28,x+312,358),40,fill='#F1F6F9',outline=navy,width=4)
            label(x,93,s,navy,46,True)
            g.line((x-310,153,x+310,153),navy,3)
            label(x,218,'Write high byte',blue,39,True)
            label(x,288,t,navy,38)
        arrow(637,135,863)
        label(750,85,'Start')
        arrow(863,290,637)
        label(750,240,'Stop')
    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',name)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)


for line in (src/'chapter-02.txt').read_text(encoding='utf-8-sig').splitlines():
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
        r.font.size=Pt(9 if len(code)>2 else 11)
        gap()
    else: para(line)

d.save(sys.argv[1])

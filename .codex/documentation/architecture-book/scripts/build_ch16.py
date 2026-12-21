from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch15.docx')
d.styles['toc 2'].paragraph_format.line_spacing=Pt(13)
d.styles['toc 1'].paragraph_format.keep_with_next=True
d.styles['toc 1'].paragraph_format.space_before=Pt(8)
d.styles['toc 1'].paragraph_format.space_after=Pt(5)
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
    key='Ch16'+label+str(len(d.paragraphs))
    num=110000+len(d.paragraphs)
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
    widths=[3.7,3.7,3.7,3.8] if rows[0].count('¦')==3 else [4.1,4.0,6.8]
    t=d.add_table(len(rows),len(widths))
    t.autofit=False
    for col,w in zip(t.columns,widths): col.width=Cm(w)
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
      'decode':('Three possible readers at $D020 in the C64 experiment','RAM returns 55, character ROM 78 and the VIC-II F2.',355),
      'io':('CPU reads at $D020 as the three port lines change','Mode 011 reads 78 from character ROM, 000 reads 55 from RAM and 111 reads F2 from I/O.',237),
      'pla':('UML sequence for a change of CPU mapping, selected calls','The port reports its effective bits to the PLA. A later simulate call configures memory.',390),
      'slots':('MSX primary slot selection, high pair on the left','E4 selects 3, 2, 1, 0 for pages 3 to 0. D4 changes the slot of page two to one.',310)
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
    if kind=='decode':
        box(192,175,182,'CPU $D020',True)
        for y,v,w in [(58,'Main RAM','$55'),(175,'Character ROM','$78'),(292,'VIC-II','$F2')]:
            arrow(374,175,580,y)
            box(795,y,210,v)
            arrow(1005,y,1180,y)
            box(1335,y,145,w,True)
    elif kind=='io':
        for i,(v,w) in enumerate([('011   Character ROM','$78'),('000   Main RAM','$55'),('111   VIC-II','$F2')]):
            x=220+530*i
            box(x,70,212,v,True)
            if i<2:arrow(x+212,70,x+318,70)
            label(x,170,w,navy,49,True)
    elif kind=='pla':
        for x,t in [(166,'Port'),(563,'Probe'),(952,'PLA'),(1333,'Memory')]:
            box(x,50,154,t,True)
            for y in range(95,373,22):g.line((x,y,x,y+12),navy,3)
        for y,a,b,t in [(160,563,166,'write $0001'),(222,166,952,'port event'),(283,563,952,'simulate'),(350,952,1333,'configure map')]:
            arrow(a,y,b,y)
            label(355 if y==222 else (a+b)//2,y-29,t,navy,35,True)
    elif kind=='slots':
        for i in range(4):
            x=364+322*i
            label(x,38,'Page '+str(3-i),navy,40,True)
            for y,v in [(120,228),(238,212)]:
                if i==0: label(95,y,'$%02X'%v,navy,46,True)
                n=(v>>(6-2*i))&3
                box(x,y,150,format(n,'02b')+'    Slot '+str(n),i==1)
    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',figure_title)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)





for line in (src/'chapter-16.txt').read_text(encoding='utf-8-sig').splitlines():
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
    elif tag=='=':
        title,expr=line[1:].split('|')
        caption('Equation',title)
        p=para('')
        p.alignment=Align.CENTER
        math=OxmlElement('m:oMath')
        r=OxmlElement('m:r')
        tx=OxmlElement('m:t')
        tx.text=expr
        r.append(tx)
        math.append(r)
        p._p.append(math)
    elif tag=='@': grid(line[1:])
    elif tag=='~':
        name,*code=line[1:].split('|')
        code=[v.replace('¤','|') for v in code]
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



from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch08.docx')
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
    key='Ch09'+label+str(len(d.paragraphs))
    num=40000+len(d.paragraphs)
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
      'pause':('Illustrative CPU progress across a host pause','The CPU completes four cycles, holds its count for two host milliseconds and resumes.',465),
      'access':('C64 nominal CPU accesses from $C000, with no stalls','Two reads for LDA, then three reads and a register write for STA.',323),
      'late':('Host time relative to the start of a one-millisecond adjustment','A check at 1.2 ms retains the 1 ms origin. A check at 2.4 ms moves the origin to 2.4 ms.',396)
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
    if kind=='pause':
        label(235,31,'CPU cycles',navy,37,True)
        for i in [0,4,8]:
            y=337-i*33
            g.line((145,y,1410,y),'#B5C9D8',3)
            label(96,y,str(i))
        for i in range(5):
            x=145+i*316
            g.line((x,72,x,339),'#B5C9D8',3)
            label(x,378,str(i))
        g.line([(145,337),(461,205),(1093,205),(1409,73)],navy,9)
        for x,y in [(145,337),(461,205),(1093,205),(1409,73)]:g.ellipse((x-11,y-11,x+11,y+11),fill=green)
        label(777,150,'Stopped at $C000',green,40,True)
        label(777,431,'Host time (ms)',navy,37,True)
    elif kind=='access':
        for x,w,txt in [(255,240,'LDA #$02'),(997,486,'STA $D020')]:
            g.rectangle((x-w,9,x+w,83),fill=navy)
            label(x,45,txt,'white',40,True)
        for i,(address,byte) in enumerate(zip(['$C000','$C001','$C002','$C003','$C004','$D020'],['A9','02','8D','20','D0','02'])):
            x=132+247*i
            label(x,124,'Cycle '+str(i),navy,35)
            g.rectangle((x-116,161,x+116,304),fill='#EFF5FA' if i<5 else '#EBF2DA')
            label(x,196,address,navy,40,True)
            label(x,261,('Read ' if i<5 else 'Write ')+'$'+byte,navy if i<5 else green,36,True)
    else:
        for i in range(4):
            x=311+i*363
            g.line((x,68,x,358),'#B5C9D8',3)
            label(x,33,str(i)+' ms',navy,36,True)
        for y,txt,z,r in [(135,'Short delay',747,674),(295,'Long delay',1182,1182)]:
            label(147,y,txt,navy,37,True)
            g.line((311,y,1400,y),navy,4)
            g.ellipse((z-12,y-12,z+12,y+12),fill=navy)
            g.polygon([(r,y+16),(r-17,y+44),(r+17,y+44)],fill=green)
            label(z+114,y-39,'1.2 ms' if y==135 else '2.4 ms',navy,36,True)
            label(r,y+72,'Origin 1.0 ms' if y==135 else 'Origin 2.4 ms',green,34,True)
    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',figure_title)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)



divider('III','Time and Execution')
for line in (src/'chapter-09.txt').read_text(encoding='utf-8-sig').splitlines():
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



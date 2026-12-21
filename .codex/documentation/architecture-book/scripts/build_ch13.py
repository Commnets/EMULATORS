from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'through-ch12.docx')
d.styles['toc 2'].paragraph_format.line_spacing=Pt(11.6)
d.styles['toc 1'].paragraph_format.space_before=Pt(6)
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
    key='Ch13'+label+str(len(d.paragraphs))
    num=80000+len(d.paragraphs)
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
      'bench':('Two C64 storage locations for the same CPU address','CPU address A003 can refer to offset 3 in BASIC ROM or offset A003 in RAM.',250),
      'uml':('UML class diagram of storage and subsets, selected members','Zero or more subsets refer to one PhysicalStorage. Each store owns a vector of bytes.',325),
      'load':('Five file bytes placed at offset three in a fresh store','Offsets zero to two contain zero. Offsets three to seven contain A9 02 8D 20 D0.',255)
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
    if kind=='bench':
        box(209,125,198,'CPU $A003',True)
        for y,region,pos in [(62,'BASIC ROM','Offset $0003'),(187,'Main RAM','Offset $A003')]:
            arrow(408,125,600,y)
            box(795,y,192,region)
            arrow(987,y,1090,y)
            box(1295,y,199,pos)
    elif kind=='uml':
        for x,title,rows in [(301,'PhysicalStorageSubset',['+ fixDefaultValues()','+ initialize()']),(1198,'PhysicalStorage',['# _data : vector<UByte>','+ size() : size_t','+ value(offset) : const UByte&'])]:
            g.rectangle((x-295,10,x+295,313),fill='#EFF5FA',outline=navy,width=4)
            g.rectangle((x-295,10,x+295,88),fill=navy)
            label(x,48,title,'white',43,True)
            for i,v in enumerate(rows): label(x,126+70*i,v,navy,37)
            if x>600:g.line((903,162,1493,162),navy,3)
        g.line((596,164,902,164),navy,5)
        g.line((873,147,902,164,873,181),navy,5)
        label(652,124,'0..*',navy,40)
        label(864,124,'1',navy,40)
    elif kind=='load':
        label(155,57,'Offset',navy,41,True)
        label(155,146,'Byte',navy,41,True)
        for i,v in enumerate('00 00 00 A9 02 8D 20 D0'.split()):
            x=350+150*i
            label(x,57,str(i))
            box(x,146,73,v,i>=3)
        g.line((727,201,727,219,1473,219,1473,201),green,5)
        label(1100,222,'',green)
    buf=BytesIO()
    im.save(buf,'PNG')
    caption('Illustration',figure_title)
    p=d.add_paragraph()
    p.paragraph_format.keep_together=True
    p.add_run().add_picture(buf,width=Cm(14.9))._inline.docPr.set('descr',alt)




divider('IV','The Memory Subsystem')
for line in (src/'chapter-13.txt').read_text(encoding='utf-8-sig').splitlines():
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



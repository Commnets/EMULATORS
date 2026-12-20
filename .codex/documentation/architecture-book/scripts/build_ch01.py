from pathlib import Path
import sys
from docx import Document
from docx.shared import Pt,RGBColor,Cm
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align
src=Path(__file__).resolve().parents[1]/'sources'
d=Document(src/'base.docx')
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
def pixels(desc):
    caption('Illustration','A colour change within one group of pixels')
    t=d.add_table(1,8)
    t._tbl.tblPr.append(element('tblDescription',val='Three blue pixels followed by five red pixels, read left to right.'))
    for i,c in enumerate(t.rows[0].cells):
        c._tc.get_or_add_tcPr().append(element('shd',fill='385B90' if i<3 else 'A63939'))
        p=c.paragraphs[0]
        p.alignment=Align.CENTER
        p.paragraph_format.space_before=p.paragraph_format.space_after=Pt(4)
        r=p.add_run('Blue' if i<3 else 'Red')
        r.font.color.rgb=RGBColor.from_string('FFFFFF')
        r.font.size=Pt(10)
    gap()
    p=para(desc)
    p.runs[0].italic=True
    p.runs[0].font.size=Pt(10)
for p in d.paragraphs: p._p.getparent().remove(p._p)
for e in d.sections[0].footer._element.xpath('.//w:t'):
    if e.text=='Página': e.text='Page'
st=d.styles.add_style('Book Contents',WD_STYLE_TYPE.PARAGRAPH)
st.base_style=d.styles['Title']
p=d.add_paragraph('Contents',st)
p.paragraph_format.page_break_before=False
outline(p,9)
field(d.add_paragraph(),r'TOC \h \z \u')
st=d.styles.add_style('Essay Section',WD_STYLE_TYPE.PARAGRAPH)
st.base_style=d.styles['Heading 1']
for line in (src/'journey.txt').read_text(encoding='utf-8-sig').splitlines():
    if line.startswith('# '): chapter(line[2:])
    elif line.startswith('!') or line.startswith('## '):
        p=d.add_paragraph(line.lstrip('!# '),'Essay Section')
        p.paragraph_format.page_break_before=line.startswith('!')
        outline(p,1)
    elif line.startswith('@'):
        name,*code=line[1:].split('|')
        caption('Listing',name)
        p=d.add_paragraph()
        p.paragraph_format.space_before=p.paragraph_format.space_after=Pt(4)
        p.paragraph_format.keep_together=True
        p._p.get_or_add_pPr().append(element('shd',fill='EFF4EA'))
        r=p.add_run('\n'.join('  '+x for x in code))
        r.font.name='Consolas'
        r.font.size=Pt(11)
        gap()
    elif line.startswith('%'): pixels(line[1:])
    elif line: para(line)
def sequence():
    from PIL import Image,ImageDraw,ImageFont
    from io import BytesIO
    im=Image.new('RGB',(1500,428),'white')
    g=ImageDraw.Draw(im)
    dark='#183D5B'
    def font(n,b=False):
        return ImageFont.truetype('C:/Windows/Fonts/calibri'+('b' if b else '')+'.ttf',n)
    for x,label in zip([200,750,1300],['6510','CPU memory view','VIC-II registers']):
        g.rounded_rectangle((x-185,5,x+185,84),10,fill=dark)
        g.text((x,43),label,font=font(39,True),anchor='mm',fill='white')
        for y in range(84,412,24):g.line((x,y,x,y+14),fill='#8299A7',width=4)
    for x,y,label in [(200,213,'write $02 to $D020'),(750,361,'write $02 at offset $20')]:
        g.line((x,y,x+549,y),fill=dark,width=5)
        g.polygon([(x+549,y),(x+518,y-15),(x+518,y+15)],fill=dark)
        g.text((x+275,y-46),label,font=font(38),fill=dark,anchor='mm')
    data=BytesIO()
    im.save(data,'PNG')
    caption('Illustration','A store seen by three participants')
    p=d.add_paragraph()
    p.paragraph_format.keep_with_next=True
    pic=p.add_run().add_picture(data,width=Cm(14.9))
    pic._inline.docPr.set('descr','The 6510 writes $02 to $D020. The memory view routes the write to VIC-II register $20.')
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
divider('I','Understanding the Problem')
for line in (src/'chapter-01.txt').read_text(encoding='utf-8-sig').splitlines():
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
        sequence()
        p=para(line[1:])
        p.runs[0].italic=True
        p.runs[0].font.size=Pt(10)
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

if '--proof' in sys.argv:
    divider('X','Putting Everything Together')
    chapter('Chapter 46. Anatomy of the Commodore 64 Emulator')
    para('Hardware overview.')
    chapter('Chapter 47. Anatomy of the ZX Spectrum Emulator')
    para('Hardware overview.')
d.save(sys.argv[1])




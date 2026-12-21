from pathlib import Path
import sys,zipfile,importlib.util
from lxml import etree as ET
from docx import Document
from docx.oxml.ns import qn
from docx.oxml import OxmlElement
root=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('contract',root/'skills/emulators-documentation-authoring/scripts/validate_document.py')
contract=importlib.util.module_from_spec(spec)
spec.loader.exec_module(contract)
tmp=Path(sys.argv[1])
out=tmp/'checked.docx'
with zipfile.ZipFile(tmp/'book.docx') as source,zipfile.ZipFile(out,'w') as dest:
    for info in source.infolist():
        data=source.read(info.filename)
        if info.filename=='word/settings.xml':
            xml=ET.fromstring(data)
            flag=xml.find(qn('w:updateFields'))
            if flag is None:
                flag=OxmlElement('w:updateFields')
                xml.insert(0,flag)
            flag.set(qn('w:val'),'true')
            data=ET.tostring(xml,encoding='UTF-8',xml_declaration=True,standalone=True)
        dest.writestr(info,data)
deferred=['missing required block: '+s for s in ('Prólogo or Foreword','Anexos or Appendices','Ilustraciones or Illustrations','Ecuaciones or Equations')]
deferred+=['missing illustration-list field','missing equation-list field']
errors=contract.validate(out,False)
assert errors==deferred,errors
d=Document(out)
toc=[p for p in d.paragraphs if p.style.name.startswith('toc ')]
print([(p.style.name,p.text[-10:]) for p in toc])
assert [p.style.name for p in toc]==['toc 1']+['toc 2']*7+['toc 1']*2+['toc 2']*9+['toc 1']+['toc 2']*9+['toc 1']+['toc 2']*8+['toc 1']*2+['toc 2']*11+['toc 1']+['toc 2']*10+['toc 1']+['toc 2']*9+['toc 1']+['toc 2']*10+['toc 1']+['toc 2']*11+['toc 1']*2+['toc 2']*8+['toc 1']+['toc 2']*10+['toc 1']+['toc 2']*10+['toc 1']+['toc 2']*8+['toc 1']*2+['toc 2']*7+['toc 1']+['toc 2']*9+['toc 1']+['toc 2']*9+['toc 1']+['toc 2']*10+['toc 1']+['toc 2']*8+['toc 1']*2+['toc 2']*9
assert [int(p.text.split('\t')[-1]) for p in toc]==[1+w for w in [1+v for v in [1+n for n in [1+i for i in [2,2,3,3,3,4,4,4,5,6,6,7,7,8,8,9,10,11,11,12,12,13,13,14,15,16,17,17,18,19,19,20,21,22,23,24,24,25]]+[27,28,28,29,29,30,30,31,32,33,34,35,36,37,37,37,38,39,40,41,42,43,44,45,46,46,47,47,48,49,50,51,51,52,53,53,54,54,55,56,57,58,59,59,60]]+[62,62,63,63,64,65,65,66,67,68,69,70,71,72,72,73,74,75,76,77,78,79,80,80,81,82,83,84,85,86,87,88,89,90,90,91,92,93,94,94,95,96,97,98,99,99,100,101,102,103,104,105,106,107,108,108,109,110,111,112,113,114]]+[116,116,117,118,119,120,121,122,123,124,125,125,126,127,128,129,130,131,132,133,134,134,135,136,137,138,139,140,141,142,143,144,144,145,146,147,148,149,150,151]]+[153,154,154,155,156,157,158,159,160,161,162]
assert len(d.tables)==82
assert [p.text for p in d.paragraphs if p.style.name=='Part']==['Part I\nUnderstanding the Problem','Part II\nThe Architecture of the Framework','Part III\nTime and Execution','Part IV\nThe Memory Subsystem','Part V\nEmulating a Processor']
prior=Document(Path(__file__).resolve().parents[1]/'sources/through-ch17.docx')
def content(doc):
    return [(p.style.name,p.text) for p in doc.paragraphs if not p.style.name.startswith('toc') and p.text]
assert content(d)[:len(content(prior))]==content(prior)
assert [c.text for t in prior.tables for row in t.rows for c in row.cells]==[c.text for t in d.tables[:76] for row in t.rows for c in row.cells]
assert len(d.inline_shapes)==len(prior.inline_shapes)+3
assert len([p for p in d.paragraphs if p.style.name=='Title' and p.text.startswith('Chapter 18.')])==1
print('Chapter 18 and prior manuscript verified')


xml=d._element.xml
assert 'Error!' not in xml and '¡Error!' not in xml
assert xml.count('REF Ch07Illustration')==3
assert len([p for p in d.paragraphs if p.text.startswith('Listing ')])==152

assert xml.count('REF Ch18Illustration')==3
assert [p.text.split()[1] for p in d.paragraphs if p.text.startswith('Listing ')][-11:]==list(map(str,range(142,153)))
assert [p.text.split()[1] for p in d.paragraphs if p.text.startswith('Illustration ') and 'Ch18Illustration' in p._p.xml and 'bookmarkStart' in p._p.xml][-3:]==['57','58','59']

assert 'SEQ Equation' in xml and 'm:oMath' in xml
assert any(p.text.startswith('Equation 1') for p in d.paragraphs)
def effective_break(p):
    setting=p.paragraph_format.page_break_before
    style=p.style
    while setting is None and style is not None:
        setting=style.paragraph_format.page_break_before
        style=style.base_style
    return setting
assert all(effective_break(p) for p in d.paragraphs if p.style.name in ('Title','Part'))

assert '¤' not in xml
assert any('|| mainEvent;' in p.text for p in d.paragraphs)
assert any('_exit |= _inputOSSystem' in p.text for p in d.paragraphs)
assert any(p.text=='Chapter 18. The CPU Architecture' and effective_break(p) for p in d.paragraphs)



def trace(name):
    lines=(tmp/name).read_text(encoding='utf-8-sig',errors='ignore').splitlines()
    assert 'PASS' in lines
    return [l.split() for l in lines if l.startswith('c') and len(l.split())==8 and l[1].isdigit()], [l.split() for l in lines if l.startswith('Bus ')]
rows,bus=trace('probe.txt')
alt,other=trace('alt.txt')
assert len(rows)==len(alt)==8 and bus==other and len(bus)==5
for i,r in enumerate(rows):
    assert [v.text for v in d.tables[-1].rows[i+1].cells[1:]]==[r[0].upper(),r[1].upper().zfill(2)+' and '+r[3].upper(),r[7]]
    assert r[0]==alt[i][0] and r[7]==alt[i][7]
for i,r in enumerate(bus):
    assert [v.text for v in d.tables[-2].rows[i+1].cells[1:]]==[r[2],', '.join(r[5:]) or 'None',r[1]]
assert alt[2][3]=='22' and rows[4][4]=='0' and rows[5][4]=='80'
print('Verified CPU traces, cycle descriptions and chapter')

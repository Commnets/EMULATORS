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
assert len(toc)==8 and all(p.text[-1] in '234' for p in toc)
assert len(d.tables)==1 and len(d.tables[0].columns)==8
assert 'Part X' not in d._element.xml
print('Opening instalment verified')


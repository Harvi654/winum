from pathlib import Path
from tempfile import TemporaryDirectory
import zipfile
from shortcut import scan

with TemporaryDirectory() as folder:
    path = Path(folder)/'acad.cuix'
    with zipfile.ZipFile(path,'w') as archive:
        archive.writestr('AcceleratorsRoot.cui','''<Root xmlns="urn:example">
        <Accelerator><KeyCombo>DELETE</KeyCombo><MacroRef MenuMacroID="ID_Erase"/></Accelerator>
        <Accelerator><KeyCombo>CTRL+DELETE</KeyCombo><MacroRef MenuMacroID="ID_Erase"/></Accelerator>
        <Accelerator Keys="Del" Macro="PRIVATE"/>
        </Root>''')
        archive.writestr('broken.xml','<')
    assert scan(path) == 'xml=1 skipped=1 accelerators=3 literal_delete=2 erase_hint=1'

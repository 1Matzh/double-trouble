"""Build two local story-catalog additions from the user's 1.0.2.1 files.
All generated resources stay in .dev. Never overwrite the install.
"""
from pathlib import Path
import subprocess as sp, re, sys, json, struct
root=Path(__file__).resolve().parent
if root.name=='tools':root=root.parent
d=root/'.dev'
if len(sys.argv)!=2: raise SystemExit('Usage: python tools/build_catalog.py GAME_DIR')
game=Path(sys.argv[1]).resolve()
exe=game/'game_scarlett_master.exe'
cli=d/'openrage-0.2.0-windows-x64/openrage-cli.exe'
work=d/'armory-059'
work.mkdir(exist_ok=True)
src=work/'double-trouble'
weapon=src/'packs.rpf/83f6a707e655062f.rpf'
catalog=src/'pack/story000/story000.rpf/f2ff6f6f5c5564c9.rpf/9db3b26141d4e80c.zmt'
catalog.parent.mkdir(exist_ok=True,parents=True)
weapon.mkdir(exist_ok=True,parents=True)
entries=[
 ('362C337E','893068AE','8b4fe6b7aae80906','short','CDABF1D5'),
 ('A4C51AAE','62725AA5','2c9b5fbdfabe10cd','long','BFAA8640'),
]
aliases={'short':0xCC576A68D33D7E54,'long':0x0F7C9AB52274E539}  # VISE picture_load keys, confirmed on 0.6.2
def wheel_icon(row):
 matches=re.findall(r'<hash_5000F2EE value="(\d+)"/>\s*<hash_1715CBB7 value="16715279227236120224"/>\s*<hash_1B60404D>[^<]+</hash_1B60404D>\s*<hash_3165B05D>hash_AB4B056D</hash_3165B05D>',row)
 return int(matches[0]) if len(matches)==1 else None
def run(*args):
 r=sp.run([cli,*args],capture_output=True,text=True)
 if r.returncode:raise RuntimeError(r.stderr[-700:])
def export(p,out):
 run('meta','to-xml',p,out,'--anyway')
 return out.read_text(encoding='utf8')
def encode(xml,like,out):
 path=work/'input.xml'
 path.write_text(xml,encoding='utf8',newline='\n')
 run('meta','from-xml',path,out,'--like',like)
def canonical(xml):
 # Only dictionary order is immaterial. Keep every associated value and array order.
 from xml.etree import ElementTree as ET
 root=ET.fromstring(xml.replace("@","_x40_"))
 for node in root.iter():
  if len(node) and len(node)%2==0 and all(c.tag==('Key' if i%2==0 else 'Value') for i,c in enumerate(node)):
   pairs=list(zip(node[::2],node[1::2]))
   node[:]=[n for pair in sorted(pairs,key=lambda kv:kv[0].get("value",kv[0].text or "")) for n in pair]
 for node in root.iter(): node.tail=None
 return ET.tostring(root)
def verify(p,expected):
 exported=export(p,work/'check.xml')
 assert exported==expected or (len(expected)<1000000 and canonical(exported)==canonical(expected)),(p,'XML differs after reimport')
 run('meta','roundtrip',p)
def extract(filename,archive,key):
 dest=work/('original-'+archive)
 run('rpf9','extract',game/filename,dest,'hash_'+archive,'--entry','hash_'+key,'--exe',exe,'--decrypt')
 return dest/('hash_'+key)
def baseline(raw):
 xml=export(raw,work/'original.xml')
 encode(xml,raw,work/'unchanged.pso')
 assert raw.read_bytes()==(work/'unchanged.pso').read_bytes(),'stock file not lossless'
 return xml
def key(k):return struct.pack('<I',int(k,16))
def stage():
 original=extract('pack/story000/story000.rpf','f2ff6f6f5c5564c9','9db3b26141d4e80c')
 stock=baseline(original)
 assert '<version value="1372"/>' in stock
 icons={}
 target=stock
 for old,new,file,family,kind in entries:
  assert new not in stock and key(new) not in original.read_bytes()
  raw=extract('packs.rpf','83f6a707e655062f',file)
  before=baseline(raw)
  assert '<hash_A99C100B>hash_'+kind+'</hash_A99C100B>' in before
  assert new not in before
  source=before
  if family=='long':
   source=export(extract('packs.rpf','83f6a707e655062f','cb2d1c3b7945a835'),work/'super.xml')
  start=source.index('    <Item type="CWeaponSpecData">\n      <Name>hash_'+old+'</Name>')
  end=source.index('\n    </Item>\n',start)+len('\n    </Item>\n')
  row=source[start:end]
  if source is not before:
   end=before.index('    <Item type="CWeaponSpecData">')
  assert row.count(old)==1
  modified=before[:end]+row.replace(old,new)+before[end:]
  result=weapon/(file+'.zmt')
  encode(modified,raw,result)
  verify(result,modified)
  # Add a sorted item and its UI record; do not change original artwork references.
  for indent,section in [('      ','hash_C53812FF'),('    ','hash_50B297C8')]:
   base=target.index('    <hash_C53812FF>\n      <Key>' if len(indent)==6 else '  <hash_50B297C8>\n    <Key>')
   stop=target.index('</'+section+'>',base)
   start=target.index('\n'+indent+'<Key>hash_'+old+'</Key>',base,stop)+1
   end=target.index('\n'+indent+'</Value>',start,stop)+len(indent)+10
   row=target[start:end]
   assert row.count(old)==(2 if len(indent)==6 else 5)
   keys=list(re.compile('^'+indent+r'<Key>hash_([A-F0-9]{8})</Key>',re.M).finditer(target,base,stop))
   assert all(a[1]<b[1] for a,b in zip(keys,keys[1:]))
   at=next(m.start() for m in keys if m[1]>new)
   clone=row.replace(old,new)
   if section=='hash_50B297C8':
    asset=wheel_icon(row)
    assert asset and str(aliases[family]) not in stock
    icons[old]=f"{asset:016x}"
    clone=clone.replace(f'value="{asset}"',f'value="{aliases[family]}"')
    assert wheel_icon(clone)==aliases[family]
   target=target[:at]+clone+target[at:]
  print(f'{family}: cloned spec, item and UI record, stock preserved',flush=True)
 # OpenRage resolves catalog keys against the donor's own map. Construct an
 # intermediate with two extra records and seed just the additional UI keys.
 staging=target
 for old,new,*_ in entries:staging=staging.replace(new,old)
 tmp=work/'template.pso'
 encode(staging,original,tmp)
 data=bytearray(tmp.read_bytes())
 for old,new,*_ in entries:
  candidates=[m.start() for m in re.finditer(re.escape(key(old)+bytes(4)+key(old)+bytes(4)),data)]
  assert len(candidates)==2,candidates
  i=candidates[int(new>old)]
  data[i:i+4]=key(new)
 tmp.write_bytes(data)
 encode(target,tmp,catalog)
 verify(catalog,target)
 for old,new,*_ in entries:
  assert catalog.read_bytes().count(key(new))==7
  assert original.read_bytes().count(key(old))==catalog.read_bytes().count(key(old))
 for language in ['661a07b6b851a2b6','8410e9bb60b98d7e']:
  out=src/f'data.rpf/{language}.rpf/8756a159d58e61f7.zldbmt.json'
  out.parent.mkdir(parents=True,exist_ok=True)
  names=['Curtas','Longas'] if language.startswith('661') else ['Shortarms','Longarms']
  out.write_text(json.dumps({'0x'+row[1]:'Dual Wield - '+title for row,title in zip(entries,names)}))
 (work/"icons.json").write_text(json.dumps(icons, indent=2))
 files=sorted(str(f.relative_to(src).as_posix()) for f in src.rglob('*') if f.is_file() and f.name!='vicerpf-mod.json')
 assert len(files)==5
 (src/'vicerpf-mod.json').write_text(json.dumps(dict(name='double-trouble',version='0.5.9',author='Double Trouble',build='1.0.2.1',description='Armeiro - duas variantes independentes',files=files),indent=2))
 print('Verified catalog, both definitions and all original records. Loose files:',src)
if __name__=='__main__':stage()

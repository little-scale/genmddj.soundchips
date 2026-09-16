#!/usr/bin/env python3
"""Validate source provenance, versions, patches and an installable Max archive."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, plistlib, re, subprocess, sys, tempfile, zipfile

root=Path(__file__).resolve().parents[1]
objects=['genmddj.ym2612~','genmddj.sn76489~','genmddj.gmi']
def require(condition,description):
 if not condition:raise RuntimeError(description)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def check_source():
 version=json.loads((root/'package-info.json').read_text())['version']
 require(re.fullmatch(r'\d+\.\d+\.\d+',version),'Invalid package version')
 require(f'project(genmddj.soundchips VERSION {version} ' in (root/'CMakeLists.txt').read_text(),'CMake/package version mismatch')
 require(f' {version} | ' in (root/'src/Commands.cpp').read_text(),'Object info/package version mismatch')
 require((root/'README.md').read_text().startswith(f'# genmddj.soundchips {version}\n'),'README version mismatch')
 require(f'— {version} controls' in (root/'docs/PARAMETERS.md').read_text(),'Controls version mismatch')
 require((root/f'docs/releases/v{version}.md').is_file(),'Release notes missing')
 for manifest in ['SOURCE_SNAPSHOT.json','FACTORY_BANK.json']:
  for entry in json.loads((root/manifest).read_text())['files']:
   require(digest(root/entry['path'])==entry['sha256'],f'Changed pinned source: {entry["path"]}')
 factory=sorted((root/'presets/ym2612/factory').glob('*.gmi'))
 source=sorted((root/'reference/genmddj/instrument-patches').glob('*.gmi'))
 require(len(factory)==len(source)==32,'Factory bank must contain 32 instruments')
 for original,distributed in zip(source,factory):
  data=bytearray(original.read_bytes());name=re.sub(r'^\s*\d+\s+','',original.stem)
  name=re.sub(r'[^A-Za-z0-9.]','',name).upper()[:8];data[62:70]=name.ljust(8).encode('ascii')
  require(bytes(data)==distributed.read_bytes(),f'Factory sound mismatch: {distributed.name}')
 patches=list((root/'help').glob('*.maxhelp'))+list((root/'examples').glob('*.maxpat'))
 require(len(patches)==10,'Expected three help patches and seven examples')
 for path in patches:
  p=json.loads(path.read_text())['patcher'];boxes=[b['box'] for b in p['boxes']];ids={b['id'] for b in boxes}
  require(len(ids)==len(boxes),f'Duplicate box ID: {path.name}')
  for line in p['lines']:
   for endpoint in ['source','destination']:require(line['patchline'][endpoint][0] in ids,f'Broken connection: {path.name}')
  for box in boxes:
   x,y,w,h=box['patching_rect'];require(x>=0 and y>=0 and x+w<=p['rect'][2] and y+h<=p['rect'][3],f'Box outside bounds: {path.name}/{box["id"]}')
 require((root/'vendor/max-sdk-base/LICENSE.md').read_bytes()==(root/'docs/MAX_SDK_LICENSE.txt').read_bytes(),'SDK license copy mismatch')
 print(f'Source checks passed for {version}: versions, provenance, factory instruments and ten patches.')
 return version

def check_archive(archive,version):
 require(sys.platform=='darwin','Bundle/signature checks require macOS')
 prefix='genmddj.soundchips/'
 with zipfile.ZipFile(archive) as z, tempfile.TemporaryDirectory(prefix='genmddj-release-check-') as directory:
  for name in z.namelist():
   p=PurePosixPath(name)
   require(not p.is_absolute() and '..' not in p.parts,f'Unsafe archive path: {name}')
   require(name.startswith(prefix) or name.startswith('__MACOSX/'),'Unexpected archive root')
   require('.git' not in p.parts and '.DS_Store' not in p.parts and not any(part.startswith('build') for part in p.parts),'Development file in archive')
  z.extractall(directory)
  package=Path(directory)/'genmddj.soundchips'
  require(json.loads((package/'package-info.json').read_text())['version']==version,'Archive version mismatch')
  bundles=sorted(p.name for p in (package/'externals').glob('*.mxo'))
  require(bundles==sorted(name+'.mxo' for name in objects),'Missing/extra external bundle')
  for name in objects:
   bundle=package/'externals'/f'{name}.mxo';executable=bundle/'Contents/MacOS'/name
   info=plistlib.loads((bundle/'Contents/Info.plist').read_bytes())
   require(info['CFBundleVersion']==version and info['CFBundleShortVersionString']==version and info['CFBundleExecutable']==name,'Bundle metadata mismatch')
   require((bundle/'Contents/PkgInfo').read_bytes()==b'iLaXmax2','Invalid Max bundle type')
   archs=subprocess.check_output(['lipo','-archs',str(executable)],text=True).split()
   require(set(archs)=={'arm64','x86_64'},f'Not universal: {name}')
   subprocess.run(['codesign','--verify','--strict','--all-architectures',str(bundle)],check=True)
   require(executable.read_bytes()==(root/'build/externals'/f'{name}.mxo/Contents/MacOS'/name).read_bytes(),f'Stale binary: {name}')
  for folder in ['externals','presets/ym2612/factory']:
   files=sorted((package/folder).glob('*.gmi'));expected=sorted((root/'presets/ym2612/factory').glob('*.gmi'))
   require([p.name for p in files]==[p.name for p in expected],f'Preset inventory mismatch: {folder}')
   for a,b in zip(files,expected):require(a.read_bytes()==b.read_bytes(),f'Preset bytes differ: {a.name}')
  for folder in ['help','examples','docs']:
   for source in (root/folder).rglob('*'):
    if source.is_file() and not source.name.startswith('.'):
     target=package/source.relative_to(root);require(target.is_file() and target.read_bytes()==source.read_bytes(),f'Missing/stale package file: {source.relative_to(root)}')
  for name in ['README.md','LICENSE','THIRD_PARTY.md','CHANGELOG.md','CONTRIBUTING.md','FACTORY_BANK.json','package-info.json']:
   require((package/name).read_bytes()==(root/name).read_bytes(),f'Stale package file: {name}')
 print(f'Archive checks passed: three signed universal bundles, 64 preset copies, help/examples and documentation.')

if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('--source-only',action='store_true');parser.add_argument('--archive',type=Path);args=parser.parse_args()
 try:
  version=check_source()
  if not args.source_only:check_archive(args.archive or root/f'dist/genmddj.soundchips-max-{version}-macOS-universal.zip',version)
 except (RuntimeError,AssertionError,KeyError,OSError,subprocess.CalledProcessError,zipfile.BadZipFile) as error:
  print(f'Release check failed: {error}',file=sys.stderr);sys.exit(1)

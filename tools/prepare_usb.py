#!/usr/bin/env python3
"""Build local staging USB folder; does not write to a physical drive or player."""
import argparse, pathlib, shutil, tarfile, hashlib, os
p=argparse.ArgumentParser();p.add_argument('private_payload',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);p.add_argument('--wad',type=pathlib.Path);p.add_argument('--doom',action='store_true');p.add_argument('--input',action='store_true');p.add_argument('--idle',action='store_true');p.add_argument('--diagnostics',action='store_true');p.add_argument('--installer',action='store_true',help='Include unvalidated, explicitly armed installer');a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[1]; out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
# Runtime archive keeps executable permissions even on Windows.
items={}
if a.wad and not a.doom: p.error('--wad requires --doom')
if a.doom and not a.wad: p.error('--doom requires a user-supplied --wad')
input_enabled=a.input or a.doom
def selected(name):
 if name.startswith('doom/') or name.startswith('rmc/apps/doom_'): return a.doom
 if name.startswith('gamepad/') or name=='enable_keyboard.sh': return input_enabled
 if name=='idle_settings.sh': return a.idle
 if name=='install_bd_region_rmc.sh': return False # historical installer, never auto-deploy
 if name=='pal_timing_probe.sh' or (name.startswith('rmc/apps/') and not name.startswith('rmc/apps/bd_region_')): return a.diagnostics
 return True
for line in (r/'evidence/runtime-sha256.tsv').read_text().splitlines()[1:]:
 name,digest,location=line.split('\t')
 if name=='bdjm51_raw_shell_v2':continue # never install the old fixed-IP unauthenticated shell
 base=(r if location=='repository' else a.private_payload)/'runtime'
 f=base/name
 if not f.is_file() or f.is_symlink() or hashlib.sha256(f.read_bytes()).hexdigest()!=digest:
  raise ValueError('Missing or changed baseline file: '+name)
 if selected(name): items[name]=f
items['recover_services.sh']=r/'runtime/recover_services.sh'
if a.wad:items['doom/doom.wad']=a.wad
with tarfile.open(out/'runtime.tar.gz','w:gz') as t:
 for name,f in sorted(items.items()):
  info=t.gettarinfo(str(f),arcname=name);info.uid=info.gid=0;info.uname=info.gname='root';info.mode=0o600 if name.endswith(('.wad','.conf')) else 0o700
  if name=='rmc/rmc_commands.conf':
   import io
   data=''.join(line+'\n' for line in f.read_text().splitlines() if line.split() and 'rmc/apps/'+line.split()[-1] in items).encode('ascii')
   info.size=len(data);t.addfile(info,io.BytesIO(data))
  else:
   with f.open('rb') as fd:t.addfile(info,fd)
(out/'runtime.sha256').write_bytes((hashlib.sha256((out/'runtime.tar.gz').read_bytes()).hexdigest()+'  runtime.tar.gz\n').encode('ascii'))
for name in ('BDJM51_TEST.SH','preflight.sh','AutoScript'):
 src=r/'usb-installer'/name;dst=out/name
 if src.is_dir():shutil.copytree(src,dst)
 else:shutil.copyfile(src,dst)
bootstrap=a.private_payload/'bootstrap/storelogprog'
if hashlib.sha256(bootstrap.read_bytes()).hexdigest()!='b335064f062e1a904732f040f8f7335c3adc741c4eeec49d82c5741b26b40c02': raise ValueError('Unexpected bootstrap hash')
shutil.copyfile(bootstrap,out/'storelogprog')
if a.installer:
 for name in ('install.sh','rollback.sh'):
  shutil.copyfile(r/'usb-installer'/name,out/name)
 shutil.copytree(r/'startup',out/'startup')
 shutil.copyfile(r/'usb-installer/BDJM51_INSTALL_ENTRY.SH',out/'BDJM51_TEST.SH')
print('Prepared USB folder:',out)
print('No APPROVE_INSTALL marker created. Review docs before copying to USB.')

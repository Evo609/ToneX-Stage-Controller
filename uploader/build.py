#!/usr/bin/env python3
"""Makes a release: the uploader with the firmware inside, for Windows and macOS.

    python3 uploader/build.py page       only uploader/out/Uploader.html
    python3 uploader/build.py windows    + the Windows package (.rar with `rar` installed, otherwise .zip)
    python3 uploader/build.py macos      + the macOS packages, Apple silicon and Intel (.zip)

Before: build the firmware with ESP-IDF, run `npm ci` in uploader/ and uploader/desk/, and
`pip install esptool pillow`. Environment: BUILD = the firmware build folder (default source/build),
RELEASE = where the packages go (default uploader/release/v<version>), ESPTOOL_PYTHON = the Python that has esptool,
RCODESIGN = rcodesign (apple-codesign), which signs the macOS app when this does not run on a Mac,
EDITION = openrig (default) or tonex, the ToneX Stage Controller for the original IK firmware,
BOARDID = ws43b (default) or ws169l, the Waveshare 1.69" in landscape, without touch (tonex only)."""
import base64,glob,gzip,json,os,shutil,subprocess,sys
H=os.path.dirname(os.path.abspath(__file__));W=os.path.dirname(H)
EDITION=os.environ.get('EDITION','openrig');BOARDID=os.environ.get('BOARDID','ws43b')
BOARDS=dict(ws43b=('Waveshare ESP32-S3 4.3B','WS43B',16),ws169l=('Waveshare ESP32-S3 LCD 1.69 (landscape)','WS169L',8))
if EDITION not in('openrig','tonex') or BOARDID not in BOARDS or (BOARDID!='ws43b' and EDITION!='tonex'): sys.exit('EDITION is openrig or tonex, BOARDID ws43b or (tonex only) ws169l')
BOARD,TAG,FLASH_MB=BOARDS[BOARDID]
IK=EDITION=='tonex';TAIL='_tonex' if IK else '';SMALL='169' if BOARDID=='ws169l' else ''
VER=open(W+f'/source/version{TAIL}.txt').read().strip();PREFIX=f'{EDITION}-{BOARDID}-'
B=os.path.abspath(os.environ.get('BUILD',W+'/source/build'));REL=os.path.abspath(os.environ.get('RELEASE',H+f'/release/v{VER}'));OUT=H+'/out'
TITLE='ToneX Stage Controller' if IK else 'OpenRig Controller';APPNAME=TITLE+' Uploader';SLUG=TITLE.replace(' ','-')+f'-{TAG}-v{VER}';FW=TITLE.lower().replace(' ','-')+f'-{BOARDID}-v{VER}'
NOTES,CHANGES,README=(f'RELEASE_NOTES{TAIL.upper()}{SMALL}.md',f'CHANGELOG{TAIL.upper()}{SMALL}.md',f'README{TAIL}{SMALL}.txt')
LANGS=('en-US','pl','de','es','fr','it')
b64=lambda d:base64.b64encode(d).decode()
run=lambda *a,**k:subprocess.run(a,check=True,**k)
def read(p):
    with open(p,'rb') as f: return f.read()
def text(p): return read(p).decode('utf8')
def flash_args(): return [tuple(l.split()) for l in text(B+'/flash_args').splitlines()[1:]]

def firmware():
    """The two .bin files, for people who use another flashing tool."""
    full,upd=f'{REL}/{FW}-full.bin',f'{REL}/{FW}-update-0x10000.bin'
    app=read(B+'/TonexController.bin');found=app[48:80].rstrip(b'\0').decode()
    if found!=PREFIX+VER: sys.exit(f'{B} holds {found}, expected {PREFIX+VER}: build the firmware first')
    run(os.environ.get('ESPTOOL_PYTHON',sys.executable),'-m','esptool','--chip','esp32s3','merge-bin','-o',full,'--flash-mode','dio','--flash-freq','80m','--flash-size',f'{FLASH_MB}MB',
        *[x for a,f in flash_args() for x in(a,f'{B}/{f}')],stdout=subprocess.DEVNULL)
    with open(upd,'wb') as f: f.write(app)
    m=read(full)
    for a,f in flash_args(): d=read(f'{B}/{f}');assert m[int(a,16):int(a,16)+len(d)]==d,f
    return full,upd

def page():
    """One HTML file with everything inside. It also works on its own in Chrome and Edge."""
    names={'bootloader':'boot','partition-table':'table','ota_data_initial':'ota','TonexController':'app','skins':'skins'};parts=[];files=''
    for a,f in flash_args():
        n=names[os.path.basename(f)[:-4]];parts.append(dict(name=n,at=int(a,16)))
        files+=f'<script type="text/plain" id="f-{n}">{b64(gzip.compress(read(f"{B}/{f}"),9,mtime=0))}</script>\n'
    known=json.loads(text(H+'/assets/known.json'))          # builds from before the version was in the header
    cfg=dict(number=VER,title=TITLE,board=BOARD,prefix=PREFIX,chip='ESP32-S3',flash=FLASH_MB*1024*1024,known=known,reset=['0.1'],parts=parts)
    run('node','-e','''const p={name:'s3only',setup(b){b.onLoad({filter:/stub_flasher.*json$/},a=>a.path.endsWith('esp32s3.json')?undefined:{contents:'null',loader:'json'})}};
require('esbuild').build({entryPoints:['src/app.js'],bundle:true,minify:true,format:'iife',target:'chrome100',charset:'utf8',outfile:'out/app.min.js',plugins:[p],logLevel:'warning'}).catch(()=>process.exit(1))''',cwd=H)
    s=text(H+'/src/page.html');F=lambda w:b64(read(H+f'/assets/Montserrat-{w}.woff2'))
    for k,v in dict(TITLE=f'{TITLE} {VER}',BOLD=F(700),MEDIUM=F(500),AMP=b64(read(H+'/assets/amp.png')),CFG=json.dumps(cfg),FILES=files,JS=text(OUT+'/app.min.js').replace('</script','<\\/script')).items(): s=s.replace('@'+k+'@',v)
    with open(OUT+'/Uploader.html','w',encoding='utf8') as f: f.write(s)

def icons():
    from PIL import Image,ImageDraw,ImageFont
    i=Image.new('RGBA',(1024,1024),(0,0,0,0));d=ImageDraw.Draw(i);d.rounded_rectangle((64,64,960,960),180,fill='#e8743b')
    d.text((512,400),'T' if IK else '1',font=ImageFont.truetype(W+'/tools/fonts/Montserrat-Bold.ttf',560),fill='#000',anchor='mm')
    a=Image.open(H+'/assets/amp.png');a=a.resize((740,740*a.height//a.width),Image.LANCZOS);i.alpha_composite(a,(142,650))
    i.resize((512,512),Image.LANCZOS).save(OUT+'/icon.png');i.save(OUT+'/icon.ico',sizes=[(x,x) for x in(16,24,32,48,64,128,256)]);i.save(OUT+'/icon.icns')

def electron(platform,arch):
    stage=OUT+'/stage';shutil.rmtree(stage,ignore_errors=True);os.makedirs(stage)
    for f in(H+'/desk/main.js',H+'/desk/preload.js',OUT+'/icon.png',OUT+'/Uploader.html'): shutil.copy(f,stage)
    with open(stage+'/package.json','w') as f: json.dump(dict(name=TITLE.lower().replace(' ','-')+'-uploader',productName=APPNAME,version=VER,main='main.js',description=f'Firmware {VER} for the {TITLE} on {BOARD}',author=f'{TITLE} contributors',license='Apache-2.0'),f)
    o=dict(dir=stage,name=APPNAME,platform=platform,arch=arch,electronVersion=json.loads(text(H+'/desk/node_modules/electron/package.json'))['version'],out=OUT+'/app',overwrite=True,asar=True,icon=OUT+'/icon',appVersion=VER,
        appBundleId='io.github.'+TITLE.lower().replace(' ','-')+'.uploader',appCategoryType='public.app-category.utilities',win32metadata=dict(CompanyName=TITLE,FileDescription=APPNAME),quiet=True)
    return run('node','-e',f"import('@electron/packager').then(({{packager}})=>packager({json.dumps(o)})).then(p=>console.log(p[0]),e=>{{console.error(e);process.exit(1)}})",cwd=H+'/desk',capture_output=True,text=True).stdout.strip().splitlines()[-1]

def folder(name):
    d=f'{OUT}/{SLUG}-{name}';shutil.rmtree(d,ignore_errors=True);os.makedirs(d);return d

def papers(d,bins,en,pl):
    """README, release notes, changelog, licences and the plain .bin files."""
    os.makedirs(d+'/firmware');os.makedirs(d+'/licenses')
    for f in bins: shutil.copy(f,d+'/firmware/')
    M=H+'/node_modules/'
    for n,f in {'esptool-js':M+'esptool-js/LICENSE','pako':M+'pako/LICENSE','spark-md5':M+'spark-md5/LICENSE','atob-lite':M+'atob-lite/LICENSE.md','Electron':H+'/desk/node_modules/electron/LICENSE','Montserrat':H+'/src/OFL.txt','TonexOneController':W+'/LICENSE'}.items(): shutil.copy(f,f'{d}/licenses/{n}.txt')
    notes=text(W+'/'+NOTES)
    if not notes.startswith(f'# {TITLE} {VER}\n'): sys.exit(f'{NOTES} is not about {TITLE} {VER}')
    for f in(CHANGES,NOTES): shutil.copy(W+'/'+f,d+'/'+f.replace('_TONEX','').replace('169.','.'))
    t=text(H+'/src/'+README)
    for k,v in dict(VER=VER,FW=FW,BOARD=BOARD,HOW_EN=en,HOW_PL=pl).items(): t=t.replace(f'@{k}@',v)
    assert '@' not in t
    with open(d+'/README.txt','w',encoding='utf-8-sig',newline='\r\n') as f: f.write(t)

def windows(bins):
    d=folder('Windows');shutil.move(electron('win32','x64'),f'{d}/{APPNAME}')
    for f in glob.glob(f'{d}/{APPNAME}/locales/*.pak'):
        if os.path.basename(f)[:-4] not in LANGS: os.remove(f)
    papers(d,bins,f'Open the folder "{APPNAME}" and start "{APPNAME}.exe".\n   Windows may warn about an unknown publisher: More info, Run anyway.',
        f'Wejdź do folderu "{APPNAME}" i uruchom "{APPNAME}.exe".\n   Windows może ostrzec o nieznanym wydawcy: Więcej informacji, Uruchom mimo to.')
    o=f'{REL}/{SLUG}-Windows-x64'
    if shutil.which('rar'):
        o+='.rar'
        if os.path.exists(o): os.remove(o)
        run('rar','a','-r','-s','-m5','-ma5','-md128m','-idq',o,os.path.basename(d),cwd=OUT);run('rar','t','-idq',o)
    else: o=shutil.make_archive(o,'zip',OUT,os.path.basename(d))
    return o

def macos(bins,arch,name):
    """macOS refuses a changed app without a signature ("is damaged"). It gets an ad-hoc one, with
       codesign on a Mac or with rcodesign elsewhere. Without either the file name says that it is unsigned."""
    d=folder('macOS-'+name);app=f'{d}/{APPNAME}.app';shutil.move(electron('darwin',arch)+f'/{APPNAME}.app',app);rcodesign=os.environ.get('RCODESIGN') or shutil.which('rcodesign');signed=bool(shutil.which('codesign') or rcodesign)
    if not shutil.which('codesign'):
        if rcodesign: run(rcodesign,'sign',app,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    else: run('codesign','--force','--deep','--sign','-',app);run('codesign','--verify','--deep','--strict',app)
    papers(d,bins,f'Start "{APPNAME}.app". The first time macOS stops it, because the publisher is not registered\n   with Apple: System Settings, Privacy & Security, Open Anyway.',
        f'Uruchom "{APPNAME}.app". Za pierwszym razem macOS go zatrzyma, bo wydawca nie jest zarejestrowany\n   w Apple: Ustawienia systemowe, Prywatność i ochrona, Otwórz mimo to.')
    o=f'{REL}/{SLUG}-macOS-{name}{"" if signed else "-unsigned"}.zip'
    if os.path.exists(o): os.remove(o)
    run('zip','-qry9',o,os.path.basename(d),cwd=OUT)           # -y keeps the links inside the frameworks
    return o

if __name__=='__main__':
    want=sys.argv[1:]
    if not want or set(want)-{'page','windows','macos'}: sys.exit(__doc__)
    os.makedirs(OUT,exist_ok=True);os.makedirs(REL,exist_ok=True);bins=firmware();page();made=[]
    if set(want)&{'windows','macos'}: icons()
    if 'windows' in want: made.append(windows(bins))
    if 'macos' in want: made+=[macos(bins,'arm64','AppleSilicon'),macos(bins,'x64','Intel')]
    for o in [*bins,*made]: print(os.path.getsize(o),o)

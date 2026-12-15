import subprocess,sys
from playwright.sync_api import sync_playwright
import os;H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));O=os.environ['OLD'];full=lambda n:open(f'{O}/OpenRig_4.3B_v{n}_jeden_plik.bin','rb').read()   # OLD = folder with the images of the development builds
page_='file://'+H+'/out/Uploader.html'
shots=len(sys.argv)>1
subprocess.run(['node_modules/.bin/esbuild','node_modules/pako/dist/pako.mjs','--bundle','--format=iife','--global-name=pako','--footer:js=window.pako=pako;','--outfile=out/pako.js','--log-level=error'],cwd=H,check=True)
with sync_playwright() as p:
    b=p.chromium.launch();c=b.new_context(viewport={'width':1180,'height':720},locale='pl-PL');c.set_default_timeout(90000)
    for f in(H+'/out/pako.js',H+'/node_modules/spark-md5/spark-md5.js',H+'/test/fake.js'): c.add_init_script(path=f)
    g=c.new_page();err=[];g.on('pageerror',lambda e:err.append(str(e)));ok=lambda n,x:print('ok  ' if x else 'FAIL',n)
    def fresh(img=None):
        g.goto(page_)
        if img: 
            import base64
            g.evaluate("t=>{const s=atob(t);for(let i=0;i<s.length;i++)FLASH[i]=s.charCodeAt(i)}",base64.b64encode(img).decode())
    T=lambda:g.inner_text('#title');M=lambda:g.inner_text('#text');click=lambda n:g.locator('#tiles button',has_text=n).click()
    def until(*t): g.wait_for_function("t=>t.includes(document.getElementById('title').textContent)",arg=list(t))
    def conn(): click('POŁĄCZ' if g.locator('#tiles button',has_text='POŁĄCZ').count() else 'SPRÓBUJ');until('Płytka gotowa','Już wgrana','Nie udało się')
    def flash(): 
        import base64; return base64.b64decode(g.evaluate("()=>{let s='';for(let i=0;i<12*1048576;i+=32768)s+=String.fromCharCode(...FLASH.subarray(i,i+32768));return btoa(s)}"))
    shot=lambda n:g.screenshot(path=f'{H}/out/shot_{n}.png') if shots else None
    def eq(f): return all(f[a:a+len(d)]==d for a,d in parts)
    import re
    B=os.environ['BUILD']+'/';parts=[(int(l.split()[0],16),open(B+l.split()[1],'rb').read()) for l in open(B+'flash_args').read().splitlines()[1:]]
    # update from v3, with settings
    old=bytearray(full(3));old[0x9000:0x9010]=b'SETTINGS12345678'
    fresh(bytes(old));shot('start');conn();print(T(),'|',M());shot('ready');ok('v3 found',g.inner_text('#number')=='0.3')
    click('AKTUALIZUJ');g.wait_for_timeout(700);shot('write');until('Gotowe!','Nie udało się');shot('done');f=flash();ok('updated',eq(f));ok('settings kept',f[0x9000:0x9010]==b'SETTINGS12345678');print(g.evaluate('FK.writes'),g.evaluate('FK.opens'))
    g.evaluate('replug()');click('KOLEJNĄ');conn();print(T(),'|',M());shot('newest');ok('newest',T()=='Już wgrana')
    # full needs a second click
    g.evaluate('FK.writes=[]');click('PEŁNE');g.wait_for_timeout(300);ok('asks',g.evaluate('FK.writes.length')==0 and 'NA PEWNO' in g.inner_text('#tiles'));shot('ask');g.locator('#tiles button').nth(1).click();until('Gotowe!','Nie udało się');f=flash();ok('full',eq(f) and set(f[0x9000:0xd000])=={255})
    # empty board
    fresh();conn();print(T(),'|',M());ok('only full',g.locator('#tiles button').count()==1);click('PEŁNE');g.locator('#tiles button').first.click();until('Gotowe!','Nie udało się');ok('empty board',eq(flash()))
    # v1 and unknown
    fresh(full(1));conn();print(M());x=bytearray(full(4));x[0x10020+150]^=1;fresh(bytes(x));conn();print(M());click('AKTUALIZUJ');g.wait_for_timeout(200);ok('unknown asks',T()=='Płytka gotowa')
    # cut cable in the middle, then again
    fresh(bytes(old));conn();g.evaluate('FK.dieAt=900000');click('AKTUALIZUJ');until('Gotowe!','Nie udało się');print(T(),'|',M());shot('fail');ok('cut',not eq(flash()))
    g.evaluate('replug()');conn();print(T(),g.inner_text('#number'),'|',M());click('AKTUALIZUJ') ;g.wait_for_timeout(200)
    if T()=='Płytka gotowa': g.locator('#tiles button').first.click()
    until('Gotowe!','Nie udało się');f=flash();ok('after cut',eq(f) and f[0x9000:0x9010]==b'SETTINGS12345678');print('baud',g.evaluate('FK.opens'))
    # trouble
    fresh(bytes(old));g.evaluate('FK.corrupt=true');conn();click('AKTUALIZUJ');until('Gotowe!','Nie udało się');print(M());ok('bad write seen',T()=='Nie udało się')
    fresh(bytes(old));g.evaluate('FK.chip=5');conn();print(M())
    fresh(bytes(old));g.evaluate('FK.size=0x17');conn();print(M())
    fresh(bytes(old));g.evaluate('FK.busyPort=true');conn();print(M())
    fresh(bytes(old));g.evaluate('FK.dead=true');conn();print(M())
    fresh();g.evaluate('FK.noPort=true');click('POŁĄCZ');g.wait_for_timeout(300);print(M())
    c2=b.new_context(viewport={'width':1180,'height':720},locale='pl-PL');h=c2.new_page();h.add_init_script("delete Navigator.prototype.serial");h.goto(page_);h.screenshot(path=f'{H}/out/shot_browser.png');print(h.inner_text('#title'),'|',h.inner_text('#text'))
    print('errors',err);b.close()

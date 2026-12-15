# every text in every language: does it fit its place
import json,os,subprocess,re;H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
from playwright.sync_api import sync_playwright
subprocess.run(['node_modules/.bin/esbuild','node_modules/pako/dist/pako.mjs','--bundle','--format=iife','--global-name=pako','--footer:js=window.pako=pako;','--outfile=out/pako.js','--log-level=error'],cwd=H,check=True)
with sync_playwright() as p:
    b=p.chromium.launch();c=b.new_context(viewport={'width':860,'height':560},locale='en-US')
    for f in(H+'/out/pako.js',H+'/node_modules/spark-md5/spark-md5.js',H+'/test/fake.js'): c.add_init_script(path=f)
    g=c.new_page();err=[];g.on('pageerror',lambda e:err.append(str(e)));U='file://'+H+'/out/Uploader.html'
    chk='''()=>{const o=[],r=e=>e.getBoundingClientRect(),s=r(document.getElementById('screen')),h=r(document.getElementById('title')),x=r(document.getElementById('text')),m=document.getElementById('meter'),T=r(document.getElementById('tiles'));
      const rng=e=>{const q=document.createRange();q.selectNodeContents(e);return q.getBoundingClientRect()};
      if(rng(document.getElementById('title')).bottom>x.top+4)o.push('title '+document.getElementById('title').textContent);
      if(x.bottom>(m.hidden?T.top:r(m).top))o.push('text '+Math.round(x.bottom-(m.hidden?T.top:r(m).top))+' '+document.getElementById('text').textContent);
      for(const t of document.querySelectorAll('.tile')){const R=r(t);for(const k of t.children){const K=rng(k);if(K.left<R.left+2||K.right>R.right-2||K.top<R.top+2||K.bottom>R.bottom-2)o.push('tile '+k.textContent)}}
      for(const n of document.querySelectorAll('nav span')){if(rng(n).width>r(n).width-4)o.push('nav '+n.textContent)}return o}'''
    def check(l,w):
        g.wait_for_timeout(80)
        for m in g.evaluate(chk): print(l,w,m)
    names={'en':'English','pl':'Polski','de':'Deutsch','es':'Español','fr':'Français','it':'Italiano'}
    v3=open(os.environ['OLD']+'/OpenRig_4.3B_v3_jeden_plik.bin','rb').read()
    for l,n in names.items():
        g.goto(U);g.click('#lang');check(l,'langs')
        if l=='de': g.screenshot(path=f'{H}/out/shot_langs.png')
        g.locator('#tiles button',has_text=n).click();check(l,'start');g.screenshot(path=f'{H}/out/l_{l}_start.png')
        assert g.inner_text('#lang')==l.upper() and g.evaluate('document.documentElement.lang')==l
        # all messages put into a failure / info screen
        g.evaluate('FK.noPort=true');g.locator('#tiles button').first.click();check(l,'noport');g.evaluate('FK.noPort=false')
        for setup,w in(("FLASH.fill(255)",'other'),("FK.chip=5",'chip'),("FK.chip=9;FK.size=0x17",'small'),("FK.size=0x18;FK.busyPort=true",'port'),("FK.busyPort=false;FK.dead=true",'noanswer')):
            g.evaluate('replug()');g.evaluate(setup);g.locator('#tiles button').first.click();g.wait_for_function("()=>!document.getElementById('lang').disabled",timeout=60000);check(l,w)
            if w=='noanswer': g.screenshot(path=f'{H}/out/l_{l}_fail.png')
            if w=='other':
                b0=g.locator('#tiles button').first;b0.click();check(l,'ask');g.reload();g.wait_for_timeout(100)
        import base64
        g.reload();g.evaluate("t=>{const s=atob(t);for(let i=0;i<s.length;i++)FLASH[i]=s.charCodeAt(i)}",base64.b64encode(v3).decode())
        g.locator('#tiles button').first.click();g.wait_for_function("()=>!document.getElementById('lang').disabled");check(l,'ready');g.screenshot(path=f'{H}/out/l_{l}_ready.png')
        g.evaluate("FK.writes=[]");g.locator('#tiles button').nth(1).click();check(l,'askfull')
        g.locator('#tiles button').first.click();g.wait_for_timeout(900);check(l,'write');g.wait_for_function("()=>!document.getElementById('lang').disabled",timeout=60000);check(l,'done');assert g.evaluate('FK.writes.length'),l;g.screenshot(path=f'{H}/out/l_{l}_done.png')
        g.evaluate('replug()');g.locator('#tiles button').first.click();g.locator('#tiles button').first.click();g.wait_for_function("()=>!document.getElementById('lang').disabled",timeout=60000);check(l,'current')
        import hashlib
        nv=bytearray(v3);nv[0x10030:0x10050]=b'openrig-ws43b-1.2.0'.ljust(32,b'\0');g.reload();g.evaluate("t=>{const s=atob(t);for(let i=0;i<s.length;i++)FLASH[i]=s.charCodeAt(i)}",base64.b64encode(bytes(nv)).decode())
        g.locator('#tiles button').first.click();g.wait_for_function("()=>!document.getElementById('lang').disabled");check(l,'newer');assert g.inner_text('#number')=='1.2.0',g.inner_text('#number');g.screenshot(path=f'{H}/out/l_{l}_newer.png')
        print(l,'done')
    g.reload();print('kept',g.inner_text('#lang'),err);b.close()

#!/usr/bin/env python3
"""Downloads the two parts of the official Android SDK the build needs, from Google's repository:
the platform (android.jar of API 37) and the build tools (aapt2, d8, zipalign, apksigner)."""
import os, sys, urllib.request, zipfile, io, re, hashlib, xml.etree.ElementTree as ET
SDK = os.environ.get('ANDROID_SDK', os.path.expanduser('~/android-sdk'))
REPO = 'https://dl.google.com/android/repository/'
xml = urllib.request.urlopen(REPO + 'repository2-3.xml').read()
root = ET.fromstring(xml)
def find(path):
    for p in root.iter('remotePackage'):
        if p.get('path') != path: continue
        for a in p.iter('archive'):
            host = a.find('host-os')
            if host is None or host.text == 'linux':
                c = a.find('complete')
                return c.find('url').text, c.find('checksum').text
    sys.exit('not in the repository: ' + path)
for path, dest in (('platforms;android-37.0', 'platforms/android-37.0'), ('build-tools;37.0.0', 'build-tools/37.0.0')):
    if os.path.isdir(os.path.join(SDK, dest)): continue
    url, sha1 = find(path)
    data = urllib.request.urlopen(REPO + url).read()
    if hashlib.sha1(data).hexdigest() != sha1: sys.exit('checksum mismatch: ' + url)
    z = zipfile.ZipFile(io.BytesIO(data)); top = z.namelist()[0].split('/')[0]
    z.extractall(os.path.join(SDK, '_tmp'))
    os.makedirs(os.path.dirname(os.path.join(SDK, dest)), exist_ok=True)
    os.rename(os.path.join(SDK, '_tmp', top), os.path.join(SDK, dest))
    for r, _, fs in os.walk(os.path.join(SDK, dest)):
        for f in fs:
            p = os.path.join(r, f)
            if not f.endswith(('.jar', '.xml', '.txt', '.properties')): os.chmod(p, 0o755)
    print('installed', path)
print('SDK ready in', SDK)

"""Refresh the static search and navigation index, missing captures and sitemap after editing docs."""
from pathlib import Path
import re, json, html
from html.parser import HTMLParser
from urllib.parse import urlsplit,unquote
from xml.sax.saxutils import escape

root=Path(__file__).resolve().parent/'docs'
base='https://oihan-az.github.io/ographics/'
order='''index start engine/index editor/index rendering/index rendering/ogfx rendering/orendergraph rendering/orenderer rendering/modules
pbr/index pbr/environment pbr/ibl pbr/lights graphics/render-features/shadow-map-generation pbr/opaque
graphics/render-features/volumetric-fog pbr/exposure pbr/output graphics/index graphics/systems/graphics-asset-management'''.split()

class Page(HTMLParser):
    def __init__(self,path):
        super().__init__()
        self.path=path
        self.group=self.title=self.intro=''
        self.headings=[]
        self.gaps=[]
        self.ids=set()
        self.links=[]
        self.active=''
        self.gap=''
        self.feed((root/path).read_text(encoding='utf-8'))
    def handle_starttag(self,tag,attrs):
        a=dict(attrs)
        ident=a.get('id')
        if ident:self.ids.add(ident)
        if tag=='html':self.group=a.get('data-group','')
        if tag in ('a','img','script','link','video'):
            self.links.extend(a[k] for k in ('src','href','poster') if a.get(k))
        if a.get('class') in ('pending','unfinished'):
            self.gap=ident
            if not ident:raise ValueError('Provide an id for each pending or unfinished item in '+self.path)
        if (tag=='h1' or (tag=='h2' and ident) or a.get('class')=='intro' or
            (tag in ('summary','strong') and self.gap)):
            self.active=tag
            self.anchor=ident
            self.text=''
    def handle_data(self,d):
        if self.active:self.text+=d
    def handle_endtag(self,tag):
        if tag!=self.active:return
        s=' '.join(self.text.split())
        if tag=='h1':self.title=s
        elif tag=='p':self.intro=s
        elif tag=='h2':self.headings.append([self.anchor,s])
        else:
            self.gaps.append([self.gap,s])
            self.gap=''
        self.active=''
def key(p):
    stem=p[:-5]
    return (order.index(stem) if stem in order else len(order),p)
paths=sorted([p.relative_to(root).as_posix() for p in root.rglob('*.html')],key=key)
# Capture paths are relative to docs. Replace a placeholder only if every file in its set is present.
import os,sys
report=['# Omega capture checklist','','Each path starts in `docs/`. Open the linked article for the original settings and shot description.','']
technical=[]
def clean(s):
    return ' '.join(html.unescape(re.sub('<[^>]*>',' ',s)).split())
def capture(m):
    block=m.group()
    files=re.search('data-media="([^"]+)"',block).group(1).split()
    anchor=re.search('id="([^"]+)"',block).group(1)
    label=clean(re.search('<summary>(.*?)</summary>',block,re.S).group(1)).split(' · ')[-1]
    instructions=[clean(p) for p in re.findall('<p>(.*?)</p>',block,re.S) if not clean(p).startswith(('Path:', 'Paths:', 'File in docs'))]
    found=[root/item for item in files]
    if any(not f.resolve().is_relative_to(root.resolve()) for f in found):
        raise SystemExit('Invalid media path in '+str(file))
    if '--apply-media' in sys.argv and all(f.is_file() and f.stat().st_size>0 for f in found):
        images=[]
        for f in found:
            url=html.escape(Path(os.path.relpath(f,file.parent)).as_posix(),quote=True)
            desc=next((x[4:].strip() for x in instructions if x.startswith('Alt:')),label)
            if len(found)>1:desc+=' — '+f.stem.replace('-',' ')
            if f.suffix=='.webm':
                images.append(f'<video controls playsinline preload="metadata" aria-label="{html.escape(desc)}" src="{url}"></video>')
            elif f.suffix=='.webp':
                images.append(f'<a href="{url}"><img loading="lazy" src="{url}" alt="{html.escape(desc)}"></a>')
            else:raise SystemExit('Unrecognized media format '+url)
        print('Filled',label)
        return f'<figure class="capture" id="{anchor}">'+''.join(images)+f'<figcaption>{html.escape(label)}</figcaption></figure>'
    report.append(f'## [{label}](docs/{path}#{anchor})')
    report.extend(['',*['- `'+name+'`' for name in files],'',*instructions,''])
    return block
for path in paths:
    file=root/path
    content=file.read_text(encoding='utf-8')
    updated=re.sub(r'<details class="pending"[^>]*data-media="[^"]+"[^>]*>.*?</details>',capture,content,flags=re.S)
    for m in re.finditer(r'<aside class="unfinished" id="([^"]+)">(.*?)</aside>',content,re.S):
        technical.append('- ['+clean(m[2].split('</strong>')[0])+'](docs/'+path+'#'+m[1]+') '+clean(m[2].split('</strong>')[1]))
    if updated!=content:file.write_text(updated,encoding='utf-8')
report.extend(['## Technical follow-up','',*technical,''])
(root.parent/'CAPTURES.md').write_text('\n'.join(report),encoding='utf-8')
pages={p:Page(p) for p in paths}
errors=[]
data=[]
for path,p in pages.items():
    for url in p.links:
        link=urlsplit(url)
        if link.scheme or link.netloc:continue
        f=root/path
        if link.path:f=f.parent/unquote(link.path)
        if f.is_dir():f=f/'index.html'
        if not f.is_file():errors.append((path,url,'file missing'))
        elif link.fragment and f.suffix=='.html':
            target=pages[f.resolve().relative_to(root.resolve()).as_posix()]
            if unquote(link.fragment) not in target.ids:errors.append((path,url,'section missing'))
    if p.group:
        data.append(dict(path=path,group=p.group,title=p.title,intro=p.intro,sections=p.headings,gaps=p.gaps))
if errors:raise SystemExit('\n'.join(map(str,errors)))
(root/'assets/catalog.js').write_text('window.omegaDocs = '+json.dumps(data,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')
(root/'sitemap.xml').write_text('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'+''.join('  <url><loc>'+escape(base+('' if p['path']=='index.html' else p['path']))+'</loc></url>\n' for p in data)+'</urlset>\n',encoding='utf-8')
print(len(data),'pages,',sum(len(p['gaps']) for p in data),'open documentation items. Local paths and links OK.')

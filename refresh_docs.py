"""Rebuild Omega navigation and the shot list. Add --apply-media to publish available shots."""
import argparse
import html
import json
import os
import re
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import urlsplit, unquote

ROOT = Path(__file__).resolve().parent / 'docs'
SITE = 'https://oihan-az.github.io/ographics/'
# Each entry is (path, nested menu labels, optional short title).
MENU = [
    ('index.html', [], ''),
    ('start.html', [], ''),
    ('engine/index.html', [], ''),
    ('editor/index.html', [], ''),
    ('rendering/index.html', [], ''),
    ('rendering/ogfx.html', [], ''),
    ('rendering/orendergraph.html', [], ''),
    ('rendering/orenderer.html', [], ''),
    ('rendering/modules.html', [], ''),
    ('pbr/index.html', ['Pipelines'], ''),
    ('pbr/environment.html', ['Modules'], ''),
    ('pbr/ibl.html', ['Modules'], ''),
    ('pbr/skybox.html', ['Modules'], ''),
    ('pbr/lights.html', ['Modules'], ''),
    ('pbr/shadows.html', ['Modules', 'Shadows'], ''),
    ('graphics/render-features/shadow-map-generation.html', ['Modules', 'Shadows'], ''),
    ('graphics/foundations/shadow-mapping.html', ['Modules', 'Shadows'], ''),
    ('graphics/foundations/cascaded-shadow-maps.html', ['Modules', 'Shadows'], ''),
    ('graphics/foundations/projected-light-bounds.html', ['Modules', 'Shadows'], ''),
    ('pbr/opaque-material.html', ['Modules'], ''),
    ('pbr/opaque.html', ['Modules', 'PBR Surfaces'], ''),
    ('pbr/pbr-opaque.html', ['Modules', 'PBR Surfaces'], ''),
    ('pbr/fog.html', ['Modules', 'Volumetric Fog'], ''),
    ('graphics/render-features/volumetric-fog.html', ['Modules', 'Volumetric Fog'], 'Fog integration and reconstruction'),
    ('graphics/foundations/participating-media.html', ['Modules', 'Volumetric Fog'], ''),
    ('graphics/foundations/froxel-grids.html', ['Modules', 'Volumetric Fog'], ''),
    ('graphics/foundations/punctual-light-filtering.html', ['Modules', 'Volumetric Fog'], ''),
    ('graphics/foundations/spatial-filtering.html', ['Modules', 'Volumetric Fog'], ''),
    ('graphics/foundations/temporal-accumulation.html', ['Modules', 'Volumetric Fog'], ''),
    ('graphics/foundations/history-rectification.html', ['Modules', 'Volumetric Fog'], ''),
    ('pbr/output.html', ['Modules', 'Tone Mapping'], ''),
    ('pbr/exposure.html', ['Modules', 'Tone Mapping'], ''),
    ('pbr/dithering.html', ['Modules'], ''),
    ('graphics/index.html', [], ''),
    ('graphics/systems/graphics-asset-management.html', [], ''),
    ('graphics/math/circle-intersection.html', [], ''),
    ('graphics/math/gauss-legendre.html', [], ''),
    ('graphics/math/quadtree-allocation.html', [], ''),
    ('graphics/math/spatiotemporal-sampling.html', [], ''),
]

def text(s):
    return ' '.join(html.unescape(re.sub(r'<[^>]+>', ' ', s)).split())

class Page(HTMLParser):
    def __init__(self, path, source):
        super().__init__()
        self.path = path
        self.ids, self.links, self.sections, self.gaps = set(), [], [], []
        self.views = {}
        self.title = self.group = self.intro = self.active = self.anchor = ''
        self.feed(source)
        self.close()

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        ident = a.get('id', '')
        if ident:
            self.ids.add(ident)
            if tag == 'figure' and a.get('data-view-label'):
                self.views.setdefault(a['data-view-label'], ident)
        if tag == 'html':
            self.group = a.get('data-group', '')
        if tag in ('a', 'img', 'script', 'link', 'video', 'source', 'audio'):
            self.links.extend(a[k] for k in ('src', 'href', 'poster') if a.get(k))
            if a.get('srcset'):
                self.links.extend(x.strip().split()[0] for x in a['srcset'].split(',') if x.strip())
        if tag == 'h1' or (tag in ('h2', 'h3', 'h4') and ident) or (tag == 'p' and a.get('class') == 'intro'):
            self.active, self.anchor, self.words = tag, ident, []

    def handle_data(self, data):
        if self.active:
            self.words.append(data)

    def handle_endtag(self, tag):
        if tag != self.active:
            return
        value = ' '.join(''.join(self.words).split())
        if tag == 'h1':
            self.title = value
        elif tag == 'p':
            self.intro = value
        else:
            self.sections.append([self.anchor, value])
        self.active = ''

def attr(s, key):
    match = re.search(r'\s'+re.escape(key)+r'="([^"]*)"', s)
    return html.unescape(match[1]) if match else ''

def media_file(target):
    path = (ROOT / target).resolve()
    if not path.is_relative_to(ROOT) or len(target.split()) != 1:
        raise ValueError('Expected one local media path per slot: '+target)
    return path

def media_tag(file, path, label):
    url = html.escape(Path(os.path.relpath(file, (ROOT / path).parent)).as_posix(), quote=True)
    name = html.escape(label, quote=True)
    if file.suffix.lower() in ('.webm', '.mp4'):
        return f'<video controls playsinline preload="metadata" aria-label="{name}" src="{url}"></video>'
    if file.suffix.lower() in ('.webp', '.png', '.jpg', '.jpeg', '.avif', '.svg'):
        return f'<a href="{url}"><img loading="lazy" decoding="async" src="{url}" alt="{name}"></a>'
    raise ValueError('Unsupported capture extension: '+url)

SLOT = re.compile(r'<figure\b[^>]*\bdata-media="[^"]+"[^>]*>.*?</figure>|<details class="pending"[^>]*data-media="[^"]+"[^>]*>.*?</details>',re.S)

def process(path, source, apply, report, seen):
    gaps = []
    def visit(m):
        block = m[0]
        head = block.split('>', 1)[0]
        name, ident = attr(head,'data-media'), attr(head,'id')
        if not ident:
            raise ValueError('Missing capture ID in '+path)
        if name in seen:
            raise ValueError('Duplicate capture target '+name+' in '+path+' and '+seen[name])
        seen[name] = path
        file = media_file(name)
        legacy = head.startswith('<details')
        if legacy:
            title = text(re.search(r'<summary>(.*?)</summary>',block,re.S)[1])
            label = title.split(' · ',1)[-1]
            instructions = ' '.join(text(s) for s in re.findall(r'<p>(.*?)</p>',block,re.S) if not text(s).startswith(('Path:', 'File in docs')))
        else:
            if 'class="om-slot"' not in block:
                return block
            caption = re.search(r'<figcaption>.*?</figcaption>',block,re.S)[0]
            label = text(caption)
            title = attr(head,'data-kind')+' · '+label
            instructions = text(re.search(r'<p>(.*?)</p>',block,re.S)[1])
        if apply and file.is_file() and file.stat().st_size:
            media = media_tag(file,path,label)
            if legacy:
                return f'<figure id="{html.escape(ident,quote=True)}" class="capture">{media}<figcaption>{html.escape(label)}</figcaption></figure>'
            return head+'>'+media+caption+'</figure>'
        gaps.append([ident,title])
        report.extend([f'### [{title}](docs/{path}#{ident})','',f'`docs/{name}`','',instructions,''])
        return block
    updated = SLOT.sub(visit,source)
    for m in re.finditer(r'<aside class="unfinished" id="([^"]+)">(.*?)</aside>',source,re.S):
        gaps.append([m[1],text(m[2])])
    return updated, gaps

def refresh(apply=False):
    pages, changes, seen = {}, {}, {}
    report = ['# Omega graphics captures', '',
              'Use **Camera timeline** for final scene motion and **Editor walkthrough** for Inspector controls, highlights and debug views. Keep camera, exposure, crop and history fixed within a comparison. Use lossless captures for pixel-level tests.', '',
              'Add each file at the listed path. Run `py refresh_docs.py --apply-media` to fill available slots. Review alt text and captions against the actual captures. This checklist is regenerated from the articles.', '']
    later = []
    graphics_count = 0
    for file in sorted(ROOT.rglob('*.html')):
        path = file.relative_to(ROOT).as_posix()
        source = file.read_text(encoding='utf-8-sig')
        entries = []
        updated, gaps = process(path,source,apply,entries,seen)
        graphics = path.startswith(('pbr/','graphics/'))
        if graphics:
            graphics_count += len(gaps)
        if entries:
            (report if graphics else later).extend(['## '+path,'',*entries])
        if updated != source:
            changes[file] = updated
        page = pages[path] = Page(path, updated)
        page.gaps = gaps
    errors = []
    for path, page in pages.items():
        for ref in page.links:
            u = urlsplit(ref)
            if u.scheme or u.netloc:
                continue
            target = ROOT/path
            if u.path:
                target = target.parent/unquote(u.path)
            if target.is_dir():
                target = target/'index.html'
            target = target.resolve()
            if not target.is_relative_to(ROOT) or not target.is_file():
                errors.append(f'{path} → missing file {ref}')
            elif u.fragment and target.suffix == '.html':
                dest = pages[target.relative_to(ROOT).as_posix()]
                if unquote(u.fragment) not in dest.ids:
                    errors.append(f'{path} → missing anchor {ref}')
    data = []
    for path, trail, short in MENU:
        if path not in pages:
            errors.append('Missing menu page '+path)
            continue
        page = pages[path]
        entry = dict(path=path,group=page.group,title=short or page.title,intro=page.intro,
                     sections=page.sections,gaps=page.gaps)
        if page.views:
            entry['sections'] += [[ident, name + ' · Debug view'] for name, ident in page.views.items()]
        if trail:
            entry['trail'] = trail
            entry['owner'] = trail[-1]
        data.append(entry)
    if errors:
        raise SystemExit('\n'.join(errors))
    if not graphics_count:
        report.extend(['All graphics slots have been filled.', ''])
    if later:
        report.extend(['# Other pending pages', '', 'These older entries are outside the graphics update.', '', *later])
    changes[ROOT.parent/'CAPTURES.md'] = '\n'.join(report)+'\n'
    changes[ROOT/'assets/catalog.js'] = 'window.omegaDocs = '+json.dumps(data,ensure_ascii=False,indent=2)+';\n'
    urls = [SITE+('' if row['path']=='index.html' else row['path']) for row in data]
    changes[ROOT/'sitemap.xml'] = '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'+''.join('  <url><loc>'+html.escape(url)+'</loc></url>\n' for url in urls)+'</urlset>\n'
    for f, data in changes.items():
        if not f.exists() or f.read_text(encoding='utf-8-sig') != data:
            f.write_bytes(data.encode('utf-8'))
    print(f'{len(pages)} HTML files checked. {graphics_count} graphics captures remaining. Local links OK.')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--apply-media',action='store_true',help='Replace each available placeholder independently.')
    refresh(parser.parse_args().apply_media)


import pathlib
d=pathlib.Path(__file__).parent
css=(d/'src/style.css').read_text()+(d/'src/cat-wood.css').read_text()
js=''.join((d/'src'/f).read_text()+'\n' for f in ['p1_engine.js','p2_widgets.js','p3_displays.js','p4_windows.js','p5_pages.js'])
base=(d/'template.html').read_text().replace('/*CSS*/',css).replace('/*JS*/',js)
docs=d/'..'/'docs'
def make(name,full,title,ptitle):
    t=base.replace('/*FULL*/','true' if full else 'false').replace('/*TITLE*/',title).replace('/*PTITLE*/',ptitle)
    dest=(docs/('mockups' if name=='clipper.html' else 'design')/('ClipperClaw-mockup.html' if name=='clipper.html' else 'design-notes.html')) if docs.exists() else d/name
    dest.parent.mkdir(parents=True,exist_ok=True); dest.write_text(t); print(dest,len(t))
make('clipper.html',False,'','Clipper Claw')
make('design.html',True,'Clipper Claw: logos and names','Clipper Claw design notes')

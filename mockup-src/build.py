import pathlib
d=pathlib.Path(__file__).parent
css=(d/'src/style.css').read_text()+(d/'src/cat-wood.css').read_text()
js=''.join((d/'src'/f).read_text()+'\n' for f in ['p1_engine.js','p2_widgets.js','p3_displays.js','p4_windows.js','p5_pages.js'])
t=(d/'template.html').read_text().replace('/*CSS*/',css).replace('/*JS*/',js)
(d/'..'/'docs'/'mockups'/'ClipperClaw-mockups.html').write_text(t); print(len(t))

"""Collect standalone blind sessions from the currently rendered software examples."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
from blind_test import player, load
from rack_compare import compare

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--plugin",type=Path,help="Render the mixer and paired unison tests with the QA Python environment")
args = parser.parse_args()
folder = Path("build/listening")
folder.mkdir(exist_ok=True)
readme = """Bentriarch | Offline listening kit

Open a single HTML file locally in a desktop browser. Set a comfortable monitoring level. Play A, B and X all the way through, then choose the letter matching X. The order can change on every trial. There are 12 trials. Use Save results at the end to keep the anonymous JSON record. Nothing is uploaded.

01  After Hours 808 with the production rack bypassed and active
02  After Hours 808 with fixed tone and an automated one-bar sweep
03  Glass and Glass Alloy bells in the same trap beat
04  Bright Glass Alloy variation with 1x and 4x audio processing
05  Wide Body 808 with Bass Anchor off and at 160 Hz
06  The same two bass settings in a trap beat
07  Fixed rate and exponential glide with identical keys and accompaniment
08  Glass dark echo and Glass Return with the same MIDI
09  The same two delay settings with the two wet returns disconnected and connected in a trap beat

All clips are software. Use one uninterrupted session per comparison. The result estimates how well you can distinguish this pair, not which version you prefer. Keep each result, including scores near chance. Repeated attempts increase the chance of a high score. The audio ID links the result to the matching HTML. The included score_abx.py is optional and runs with Python 3.9 or newer.

To recheck a saved score, run python3 score_abx.py 01-Weight.html Bentriarch-XXXXXXXXXXXX.json with your actual filenames.
"""
if args.plugin:
    from voicing_beat import render
    voicing = render(args.plugin.resolve(), verbose=False)
    readme = readme.replace("\n\nAll clips", "\n10  Two triangle oscillators through symmetric and asymmetric mixers\n11  Dusk detuned rolling chords with Reset and Paired + update in a trap beat\n12  The same two chords in isolation\n\nAll clips")
    from mixer_abx import build
    with TemporaryDirectory() as tmp:
        output = Path(tmp)/"control"
        report = build(Path("build/mixer-sweep/Mixer-2-17.wav"),args.plugin,output,
                       2,1.,"Symmetric","software")
        mixer_page = (output/"listen.html").read_text()
clips = [
    ("01-Weight","rack/808-Bypass","rack/808-Rack"),
    ("02-Tone","Tone-A","Tone-Sweep"),
    ("03-Beat","Glass-beat","Glass-Alloy-beat"),
    ("04-Ring","Ring-1x","Ring-4x"),
    ("05-Anchor","anchor/Wide","anchor/Anchor"),
    ("06-Anchor-Beat","anchor/wide-beat","anchor/anchor-beat"),
    ("07-Glide","glide/Rate","glide/Exponential"),
    ("08-Return","returns/Bell-Dark","returns/Bell-Return"),
    ("09-Return-Beat","returns/Beat-Dark","returns/Beat-Return"),
]
with ZipFile("build/Bentriarch-Listening.zip","w",ZIP_DEFLATED) as z:
    z.writestr("Read me.txt",readme)
    z.write("score_abx.py")
    for title,a,b in clips:
        pair,levels=compare([load(Path("build")/(name+".wav")) for name in (a,b)])
        page,key=player([pair])
        path=folder/(title+".html")
        path.write_text(page)
        z.write(path,path.name)
        print(title,key,"LUFS and dBTP",levels)
    if args.plugin:
        path = folder/"10-Mixer.html"
        path.write_text(mixer_page)
        z.write(path,path.name)
        print(path.stem,report["audioID"],"LUFS and dBTP",report["playback_lufs_dbtp"])
        for index,(tag,key,metrics) in enumerate(voicing,11):
            path = folder/f"{index:02}-Voicing-{tag}.html"
            path.write_bytes(Path(f"build/Voicing-{tag}-ABX.html").read_bytes())
            z.write(path,path.name)
            print(path.stem,key,"LUFS and dBTP",metrics)

from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import numpy as np
from delay_reference import analyze,build,record,load,write24
plugin=Path(sys.argv[1]).resolve()
for rate in (48000,96000):
    with TemporaryDirectory() as tmp:
        source=Path(tmp)/"control"
        record(plugin,source,rate,"Off")
        out=Path(tmp)/"test"
        report=build(source,plugin,out,"BBD bright","software")
        assert report["audioID"] in (out/"listen.html").read_text()
        for note in report["plugin"]["notes"]:
            assert max(abs(np.array(note["delay_ms"])-375))<=3
            assert max(note["color_change_db"])<-5
        wet=source/"Delay-wet.wav"
        _,x=load(wet)
        for bad in (x*0,x*[1,0],np.roll(x,rate//10,axis=0),x[:-1]):
            write24(wet,bad,rate)
            try:
                analyze(source)
            except ValueError:
                continue
            raise AssertionError("Invalid reference accepted")
        print(rate,"Hz software control vs BBD bright, three matched wet pairs and four rejected inputs PASS",report["plugin"]["notes"][0],flush=True)

"""Measure public MonoSounds previews in memory, retaining only statistics."""
from pathlib import Path
import re
import subprocess
import numpy as np

page = "https://monosounds.studio/product/moog-matriarch-samples/"
def fetch(url):
    return subprocess.check_output(["curl", "-fsSL", "--retry", "2", "--max-time", "30", url])

html = fetch(page).decode()
urls = list(dict.fromkeys(re.findall(r'https://monosounds\.studio/wp-content/uploads/[a-zA-Z0-9/_.-]+\.mp3', html)))
assert len(urls) == 17
print("preview,duration_s,peak_window_ms,active_span_s,low_power_pct,high_power_pct")
for url in urls:
    pcm = subprocess.run(["ffmpeg", "-v", "error", "-i", "-", "-ac", "1",
                          "-ar", "24000", "-f", "f32le", "-"],
                         input=fetch(url), stdout=subprocess.PIPE, check=True).stdout
    x = np.frombuffer(pcm, dtype="<f4").astype(float)
    y = x[:len(x)//240*240].reshape(-1,240)
    rms = np.mean(y*y,axis=1)**.5
    active = np.flatnonzero(rms >= rms.max()*.01)
    power = abs(np.fft.rfft(x-x.mean()))**2
    hz = np.fft.rfftfreq(len(x), 1/24000)
    pct = lambda mask: power[mask].sum()*100/power.sum()
    print(f"{Path(url).stem},{len(x)/24000:.3f},{(rms.argmax()-active[0])*10},"
          f"{(active[-1]-active[0]+1)*.01:.2f},{pct(hz<150):.2f},{pct(hz>2000):.2f}",flush=True)

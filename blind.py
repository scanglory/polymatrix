"""Run after rendering. Use headphones at a comfortable level."""
import secrets, subprocess, csv
from pathlib import Path
p=Path("evidence")
order=[0,1,2]
secrets.SystemRandom().shuffle(order)
notes=[]
for label,model in zip("ABC",order):
    while True:
        subprocess.run(["afplay",str(p/f"48000_{model}_4.wav")],check=True)
        note=input(f"{label} — describe resonance, grit and preference (Enter replays) ")
        if note.strip():
            notes.append((label,model,note))
            break
with (p/"listening.csv").open("a") as out:
    csv.writer(out).writerows(notes)
print(notes)

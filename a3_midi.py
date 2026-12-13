"""The standard ten-second MIDI 57 reference performance."""

def stimulus():
    # Type 0, 480 ticks per quarter, 120 BPM. 960 ticks per second.
    track=bytes.fromhex("00 ff 51 03 07 a1 20")
    for i in range(3):
        track+=bytes.fromhex("87 40" if i==0 else "8f 00")
        track+=bytes.fromhex("90 39 64 87 40 80 39 00")
    track+=bytes.fromhex("8f 00 ff 2f 00")
    midi=bytes.fromhex("4d546864 00000006 0000 0001 01e0 4d54726b")
    return midi+len(track).to_bytes(4,"big")+track

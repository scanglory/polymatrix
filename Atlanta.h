#pragma once
// After Hours, 128 BPM. Positions and gate lengths are in sixteenths.
template <typename Set, typename Note>
void atlantaPart(int part, Set set, Note note) {
  set("wave", 3);
  set("voices", part == 2 ? 2 : 0);
  if (part == 0) {
    set("spread", 0);
    set("space", 0);
    set("cutoff", 515);
    set("res", .05f);
    set("drive", 2.65f);
    set("attack", 3);
    set("ampDecay", 1200);
    set("ampSustain", .4f);
    set("release", 83);
    set("osc2Shape", 3);
    set("osc2Level", .48f);
    set("osc3Level", .18f);
    set("osc3Range", 3);
    set("osc4Level", 0);
    set("glide", 98);
    set("legatoGlide", 1);
    set("filterAttack", 2);
    set("filterDecay", 72);
    set("filterSustain", 0);
    for (int i = 0; i < 3; i++)
      set("patch_2_" + String(i), 1);
    for (int p : {32, 96, 160, 224}) {
      note(p, 30, 8.6);
      note(p + 10, 30, 2.5);
      if (p != 224) {
        note(p + 13, 42, 1.3);
        note(p + 14, 30, 1.6);
      }
      note(p + 16, 30, 4.6);
      note(p + 22, 33, 2.6);
      note(p + 26, 31, 2.25);
      note(p + 28, 30, 3.1);
      if (p >= 224)
        break;
      note(p + 32, 26, 8.6);
      note(p + 42, 26, 1.45);
      note(p + 45, 38, 1.45);
      note(p + 48, 25, 5.7);
      note(p + 55, 25, 3.25);
      if (p != 96) {
        note(p + 58, 37, 1.4);
        note(p + 59, 30, 2.5);
      }
    }
  } else if (part == 1) {
    set("osc2Range", 4);
    set("osc2Level", .32f);
    set("osc2Tune", 17);
    set("osc3Range", 3);
    set("osc3Tune", 704);
    set("osc3Level", .34f);
    set("osc4Shape", 3);
    set("osc4Level", .22f);
    set("cutoff", 1750);
    set("envDepth", 2.7f);
    set("filterAttack", 2);
    set("filterDecay", 245);
    set("filterSustain", 0);
    set("attack", 3);
    set("ampDecay", 580);
    set("ampSustain", .04f);
    set("release", 390);
    set("wet", .24f);
    set("timeMs", 351.56f);
    set("offsetMs", -117);
    set("cross", 2);
    set("feedback", .32f);
    for (int p : {0, 32, 64, 96, 128, 160, 192, 224}) {
      if (p == 128)
        continue;
      note(p, 73, 2.3);
      note(p + 3, 74, 1.1);
      note(p + 4.5, 73, 1.7);
      note(p + 10, 69, 2.4);
      note(p + 14, 66, 1.3);
      if (p == 96 || p == 224)
        continue;
      note(p + 19, p % 64 ? 67 : 78, 2.1);
      note(p + 22, 66, 1.8);
      note(p + 27, 65, 1.45);
      note(p + 29, 66, 1.65);
    }
  } else if (part == 2) {
    set("wave", 2);
    set("osc2Shape", 1);
    set("osc2Level", .5f);
    set("cutoff", 760);
    set("space", .77f);
    set("attack", 310);
    set("release", 920);
    set("patch_1_6", .085f);
    set("spread", 9);
    int chords[][4] = {
        {54, 61, 66, 69}, {54, 61, 67, 69}, {50, 57, 61, 66}, {49, 56, 62, 65}};
    for (int i = 0; i < 16; i++)
      for (int key : chords[(i + 2) % 4])
        note(16 * i, key, i == 15 ? 8 : 13);
  } else {
    set("osc2Shape", 3);
    set("osc2Level", .55f);
    set("osc3Range", 3);
    set("osc3Level", .22f);
    set("osc4Level", 0);
    set("noise", .016f);
    set("cutoff", 1620);
    set("attack", 85);
    set("release", 370);
    set("glide", 105);
    set("legatoGlide", 1);
    set("patch_0_0", .048f);
    set("wet", .31f);
    set("timeMs", 469);
    set("offsetMs", -117);
    set("feedback", .29f);
    for (int p : {0, 64, 128, 192}) {
      note(p + 8, 78, 4.25);
      note(p + 12, 76, 1.4);
      note(p + 13, 74, 2.2);
      note(p + 16, 73, 5.1);
      note(p + 23, 69, 2.3);
      note(p + 25, 73, 3.3);
    }
  }
}

#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace SoundHelp {
using namespace juce;

inline String effect(const String& name) {
  const auto n = name.toLowerCase();
  if (n.startsWith("osc ")) {
    if (n.endsWith("level")) return "Raise this oscillator in the mix. Stronger combined levels can add grit.";
    if (n.endsWith("tune")) return "A few cents add beating. Use +300 for a minor third or +700 for a fifth at the same octave.";
    if (n.endsWith("range")) return "8 ft is normal pitch. 16 ft drops an octave and 4 ft raises one.";
    if (n.endsWith("waveform")) return "Triangle sounds soft, saw sounds bright and pulse sounds hollow. Global follows the top menu.";
    if (n.endsWith("linear fm")) return "A slow source bends pitch. An audio oscillator adds metallic overtones. Choose an FM source first.";
    if (n.endsWith("pulse depth")) return "Move the pulse width for a hollow, shifting tone. Choose Pulse and a PWM source first.";
    if (n.endsWith("gain depth")) return "Set how far the gain source moves this voice in and out of the mix. Negative reverses the movement.";
  }
  if (n.startsWith("attenuator ") || n.startsWith("route "))
    return "Scale the input before it reaches its destination. Negative inverts the signal. With DC, this sets a steady offset.";
  static constexpr struct { const char* key; const char* tip; } tips[] = {
    {"cutoff","Raise to brighten a low-pass sound or remove more bass in high-pass mode. Try 500 Hz with an LFO for a dark pulse."},
    {"resonance","Emphasize the band near cutoff. High settings can ring loudly."},
    {"resonance 2","Shape the second filter peak independently after unlinking resonance."},
    {"spacing","Separate the filter cutoffs. Stereo mode changes the colour of each side. In series this shapes the pass band."},
    {"drive","Push the mixer harder for a denser, rougher sound. Reduce if the chord loses definition."},
    {"attack","Short gives a sharp start. Longer fades the note in."},
    {"amp attack","Short gives a sharp start. Longer fades the note in."},
    {"amp decay","Set how quickly the initial hit falls to the held level."},
    {"amp sustain","Raise for a steady chord. Lower for a pluck that fades while you hold the key."},
    {"release","Lengthen the tail after key-up. Shorten it to separate fast notes."},
    {"amp release","Lengthen the tail after key-up. Shorten it to separate fast notes."},
    {"filter attack","Lengthen the opening sweep. Negative filter amount sweeps down instead."},
    {"filter decay","Set how quickly the initial filter sweep settles. Short decay makes a pluck."},
    {"filter sustain","Set how much of the filter sweep remains while a note is held."},
    {"filter release","Set how slowly the filter returns after key-up. Leave some amp release to hear it."},
    {"filter amount","Positive opens the cutoff with the envelope. Negative closes it. Zero leaves cutoff steady."},
    {"noise","Blend in hiss for breath or a percussion attack."},
    {"delay","Blend in the echoes. At zero you hear the dry signal."},
    {"feedback","Feed echoes back for more repeats. High settings can build up quickly."},
    {"delay time","Space repeats farther apart. Moving this during a note can bend the echo pitch."},
    {"delay spacing","Offset the left and right repeat times for a wider echo."},
    {"delay motion","Add pitch wobble to the repeats. Raise the delay mix to hear it."},
    {"clocked delay time","Choose how much of a beat separates the echoes."},
    {"left delay division relative to right","Change the rhythm of left echoes relative to the right."},
    {"volume","Set the instrument output level. Lower it before adding strong resonance."},
    {"fine tune","Shift the whole instrument slightly to match another source."},
    {"key tracking","Raise to open the filter as you play higher notes."},
    {"glide","Lengthen the pitch slide between notes. Try overlapping two bass notes."},
    {"detune","Spread oscillator pitches slightly for a thicker, beating sound."},
    {"pitch variance","Increase tuning differences between voices for a less uniform attack."},
    {"oscillator drift","Let tuning wander slowly for movement in sustained notes."},
    {"tune span","Change the pitch range available on the oscillator tuning controls."},
    {"noise high pass","Remove low rumble from noise, leaving a brighter hiss."},
    {"instrument level","Blend in the external audio input if your host is feeding it."},
    {"mixer gate hold","Let a released oscillator linger briefly to smooth chord changes."},
    {"main rate","Set how fast the main LFO moves its targets. 5 Hz gives eighth-note pulses at 150 BPM."},
    {"aux rate","Set the second LFO speed. Try a slow filter sweep against a faster main pulse."},
    {"pitch amount","Increase pitch movement for vibrato. Raise the mod wheel or wheel floor to hear it."},
    {"cutoff amount","Sweep the filter with the main LFO. Negative reverses the sweep. Check the mod wheel."},
    {"aux cutoff","Sweep cutoff with the auxiliary LFO. Negative reverses the direction."},
    {"pwm amount","Move pulse width for a shifting, hollow sound. Use a pulse waveform."},
    {"wheel floor","Set how much modulation remains with the mod wheel down."},
    {"velocity depth","Set how strongly playing harder changes the selected velocity target."},
    {"pressure depth","Set how strongly aftertouch moves the pressure target while you hold a note."},
    {"pitch wheel","Bend held notes up or down within the selected bend range."},
    {"mod wheel","Bring in the assigned modulation while playing."},
    {"free rate","Set steps per second when the pattern uses its own clock."},
    {"arp rate","Set steps per second in Free mode. Higher runs the pattern faster."},
    {"gate length","Shorten each step for clipped notes or lengthen it for a smoother line."},
    {"arp gate","Shorten each step for clipped notes or lengthen it for a smoother line."},
    {"swing","50% is straight. Increase it to delay alternate steps for bounce."},
    {"weight","Add low-end body with the FX rack on."},
    {"bite","Bring out edge and grit so the sound cuts through a mix."},
    {"motion fx","Add movement and width to a steady sound."},
    {"bloom","Add space around the sound and let the tail spread out."},
    {"octave sub","Blend in a lower octave for deeper bass. Try a single clean note."},
    {"low drive","Saturate the lows to thicken the bass."},
    {"high drive","Add grit to the upper frequencies while keeping the lows clearer."},
    {"compress","Reduce the difference between peaks and quieter notes."},
    {"bell hz","Choose the band to brighten or cut. Set Bell gain away from zero first."},
    {"bell gain","Boost or cut the band selected by Bell Hz."},
    {"bell q","Higher focuses the EQ on a narrower band."},
    {"chorus","Blend in shifting copies for a wider, thicker sound."},
    {"reverb","Increase the room tail around the notes."},
    {"stereo width","Zero folds to mono. Above 100% emphasizes differences between the sides."},
    {"soft clip","Round off peaks and add harmonics to loud notes."},
    {"output trim","Adjust the rack output to match the bypassed level."},
    {"tone a to b","Blend between two sounds. Use A and B to hear each endpoint."},
    {"selected cable depth","Drag farther from zero for a stronger effect. Negative inverts the source. Zero unplugs."},
    {"bipolar modulation depth","Drag farther from zero for a stronger effect. Negative inverts the source. Zero unplugs."}
  };
  for (const auto& item : tips) if (n == item.key) return item.tip;
  return {};
}

inline void install(Component& root) {
  if (auto* knob = dynamic_cast<Slider*>(&root)) {
    auto tip = effect(knob->getTitle());
    if (tip.isNotEmpty()) {
      auto existing = knob->getTooltip();
      if (existing.isNotEmpty()) tip += " " + existing;
      knob->setTooltip(tip);
    }
  }
  for (auto* child : root.getChildren()) install(*child);
}
}

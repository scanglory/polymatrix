#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using namespace juce;
static_assert(std::is_base_of_v<Component, MidiKeyboardComponent>);
static_assert(std::is_base_of_v<Component, Slider>);
static_assert(std::is_base_of_v<LookAndFeel, LookAndFeel_V4>);
static_assert(sizeof(AudioProcessorValueTreeState::SliderAttachment)>0);
static_assert(sizeof(FlexBox)>0 && sizeof(Grid)>0);
static_assert(sizeof(dsp::BallisticsFilter<float>)>0);
void checkPath(Path& p){p.cubicTo(0,0,1,1,2,2);}

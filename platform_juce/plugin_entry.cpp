#include <juce_audio_processors/juce_audio_processors.h>

#include "miniacid_processor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new MiniAcidAudioProcessor();
}

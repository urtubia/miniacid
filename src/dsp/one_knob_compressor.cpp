#include "one_knob_compressor.h"

#include <math.h>

OneKnobCompressor::OneKnobCompressor()
  : amount_(0.0f),
    mix_(1.0f),
    enabled_(false),
    envelope_(0.0f),
    sampleRate_(22050.0f),
    attackCoeff_(0.25f),
    releaseCoeff_(0.02f) {
  setSampleRate(sampleRate_);
}

void OneKnobCompressor::setSampleRate(float sampleRate) {
  if (sampleRate <= 0.0f) sampleRate = 22050.0f;
  sampleRate_ = sampleRate;

  constexpr float kRefSampleRate = 22050.0f;
  constexpr float kRefAttackCoeff = 0.25f;
  constexpr float kRefReleaseCoeff = 0.02f;

  float attackPole = 1.0f - kRefAttackCoeff;
  float releasePole = 1.0f - kRefReleaseCoeff;
  float exponent = kRefSampleRate / sampleRate_;

  attackPole = powf(attackPole, exponent);
  releasePole = powf(releasePole, exponent);

  attackCoeff_ = 1.0f - attackPole;
  releaseCoeff_ = 1.0f - releasePole;
}

void OneKnobCompressor::setAmount(float amount) {
  if (amount < 0.0f)
    amount = 0.0f;
  if (amount > 1.0f)
    amount = 1.0f;
  amount_ = amount;
}

void OneKnobCompressor::setMix(float mix) {
  if (mix < 0.0f)
    mix = 0.0f;
  if (mix > 1.0f)
    mix = 1.0f;
  mix_ = mix;
}

void OneKnobCompressor::setEnabled(bool on) {
  enabled_ = on;
  if (!enabled_) {
    envelope_ = 0.0f;
  }
}

bool OneKnobCompressor::isEnabled() const { return enabled_; }

float OneKnobCompressor::process(float input) {
  if (!enabled_) {
    return input;
  }

  float level = fabsf(input);
  if (level > envelope_) {
    envelope_ += (level - envelope_) * attackCoeff_;
  } else {
    envelope_ += (level - envelope_) * releaseCoeff_;
  }

  float threshold = 0.7f - 0.55f * amount_;
  float ratio = 1.0f + amount_ * 7.0f;
  float gain = 1.0f;
  if (envelope_ > threshold) {
    float compressed = threshold + (envelope_ - threshold) / ratio;
    gain = compressed / (envelope_ + 0.000001f);
  }

  float makeup = 1.0f + amount_ * 0.5f;
  float wet = input * gain * makeup;
  return input * (1.0f - mix_) + wet * mix_;
}

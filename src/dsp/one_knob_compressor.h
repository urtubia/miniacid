#pragma once

class OneKnobCompressor {
public:
  OneKnobCompressor();
  void setSampleRate(float sampleRate);
  void setAmount(float amount);
  void setMix(float mix);
  void setEnabled(bool on);
  bool isEnabled() const;
  float process(float input);

private:
  float amount_;
  float mix_;
  bool enabled_;
  float envelope_;
  float sampleRate_;
  float attackCoeff_;
  float releaseCoeff_;
};

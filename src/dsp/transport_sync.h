#pragma once

struct HostTransportState {
  bool hasTempo = false;
  float tempoBpm = 0.0f;

  bool hasIsPlaying = false;
  bool isPlaying = false;
};

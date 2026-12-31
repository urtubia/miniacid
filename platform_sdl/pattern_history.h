#pragma once

#include <array>
#include <map>
#include <string>
#include <vector>
#include "../scenes.h"

namespace pattern_edit {

// Snapshots own their data. Copying AutomationLane itself aliases the node pool.
struct Lane {
  bool enabled;
  std::vector<uint16_t> points;
  std::vector<std::string> options;

  explicit Lane(const AutomationLane& lane) : enabled(lane.enabled) {
    for (int i = 0; i < lane.nodeCount; ++i) {
      const auto& node = lane.nodes()[i];
      points.push_back((node.x << 8) | node.y);
    }
    for (int i = 0; i < lane.optionCount; ++i) options.emplace_back(lane.optionLabelAt(i));
  }

  bool operator==(const Lane& other) const {
    return enabled == other.enabled && points == other.points && options == other.options;
  }

  void write(AutomationLane& lane) const {
    if (points.empty()) lane.clear();
    lane.clearOptions();
    for (size_t i = 0; i < options.size(); ++i) lane.setOptionLabel(i, options[i].c_str());
    lane.enabled = enabled;
    lane.nodeCount = points.size();
    for (size_t i = 0; i < points.size(); ++i) {
      lane.nodes()[i] = {static_cast<uint8_t>(points[i] >> 8), static_cast<uint8_t>(points[i])};
    }
  }
};

// One word per column: note + flags, or eight hits + accent.
using Steps = std::array<uint16_t, kSequencerSteps>;

inline Steps read(const SynthPattern& pattern) {
  Steps result{};
  for (int i = 0; i < kSequencerSteps; ++i) {
    const auto& step = pattern.steps[i];
    result[i] = ((step.note + 1) << 2) | (step.slide << 1) | step.accent;
  }
  return result;
}

inline void write(SynthPattern& pattern, const Steps& steps) {
  for (int i = 0; i < kSequencerSteps; ++i)
    pattern.steps[i] = {(steps[i] >> 2) - 1, bool(steps[i] & 2), bool(steps[i] & 1)};
}

inline Steps read(const DrumPatternSet& pattern) {
  Steps result{};
  for (int i = 0; i < kSequencerSteps; ++i) {
    result[i] = pattern.accents[i];
    for (const auto& voice : pattern.voices) result[i] = (result[i] << 1) | voice.steps[i].hit;
  }
  return result;
}

inline void write(DrumPatternSet& pattern, const Steps& steps) {
  for (int i = 0; i < kSequencerSteps; ++i) {
    int bits = steps[i];
    for (int v = DrumPatternSet::kVoices - 1; v >= 0; --v) {
      pattern.voices[v].steps[i].hit = bits & 1;
      bits >>= 1;
    }
    pattern.accents[i] = bits;
  }
}

template<class Pattern>
class History {
  struct Edit {
    Steps steps;
    // Only pastes replace automation. Remember what was pasted to detect later edits.
    std::vector<Lane> before, after;
    int gesture = 0;
  };
  // Each scene slot has a stable address. Forget all keys on scene replacement.
  std::map<Pattern*, std::vector<Edit>> histories_;
  Steps clipboard_{};
  std::vector<Lane> lanes_;

  void push(Pattern& target, Edit edit) {
    auto& stack = histories_[&target];
    if (stack.size() == 2) stack.erase(stack.begin());
    stack.push_back(std::move(edit));
  }

  static std::vector<Lane> capture(const Pattern& pattern) {
    std::vector<Lane> result;
    for (const auto& lane : pattern.automation) result.emplace_back(lane);
    return result;
  }

  static bool restore(Pattern& pattern, const std::vector<Lane>& lanes) {
    // Reserve every destination before overwriting any musical data.
    for (size_t i = 0; i < lanes.size(); ++i) {
      if (!pattern.automation[i].ensureCapacity(lanes[i].points.size())) return false;
    }
    for (size_t i = 0; i < lanes.size(); ++i) lanes[i].write(pattern.automation[i]);
    return true;
  }

 public:
  void clear() { histories_.clear(); }
  bool canPaste() const { return !lanes_.empty(); }
  bool canUndo(Pattern& target) const { return histories_.count(&target) != 0; }

  void record(Pattern& target, const Steps& initial, int gesture, bool repeat) {
    if (initial == read(target)) return;
    auto it = histories_.find(&target);
    if (repeat && it != histories_.end() && it->second.back().gesture == gesture) return;
    push(target, {initial, {}, {}, gesture});
  }

  void copy(const Pattern& source) {
    clipboard_ = read(source);
    lanes_ = capture(source);
  }

  bool paste(Pattern& target) {
    if (!canPaste()) return false;
    Edit edit{read(target), capture(target), lanes_};
    if (edit.steps == clipboard_ && edit.before == lanes_) return true;
    if (!restore(target, lanes_)) return false;
    write(target, clipboard_);
    push(target, std::move(edit));
    return true;
  }

  bool undo(Pattern& target) {
    auto it = histories_.find(&target);
    if (it == histories_.end()) return false;
    auto& edit = it->second.back();
    if (!edit.before.empty()) {
      auto current = capture(target);
      for (size_t i = 0; i < current.size(); ++i) {
        if (current[i] == edit.after[i]) current[i] = edit.before[i];
      }
      if (!restore(target, current)) return false;
    }
    write(target, edit.steps);
    it->second.pop_back();
    if (it->second.empty()) histories_.erase(it);
    return true;
  }
};
} // namespace pattern_edit

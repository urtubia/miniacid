#include <cassert>
#include "platform_sdl/pattern_history.h"

int main() {
  using namespace pattern_edit;
  History<SynthPattern> synth;
  SynthPattern a{}, b{};
  a.steps[0] = {-1, true, false};
  auto initial = read(a);
  a.steps[0].note = 36;
  synth.record(a, initial, 'a', false);
  auto next = read(a);
  a.steps[0].note++;
  synth.record(a, next, 'a', true);
  assert(synth.undo(a) && read(a) == initial && !synth.canUndo(a));
  synth.record(a, initial, 'a', false);
  assert(!synth.canUndo(a));
  for (int i = 0; i < 3; ++i) {
    auto before = read(a);
    a.steps[0].note = 40 + i;
    synth.record(a, before, 'a', false);
  }
  assert(!synth.canUndo(b));
  synth.copy(a);
  assert(synth.paste(b) && read(b) == read(a));
  assert(synth.undo(a) && a.steps[0].note == 41);
  assert(synth.undo(a) && a.steps[0].note == 40);
  assert(!synth.undo(a) && synth.canUndo(b));
  synth.clear();
  assert(!synth.canUndo(b));

  History<DrumPatternSet> drums;
  DrumPatternSet source{}, dest{};
  source.voices[7].steps[10].hit = true;
  source.accents[4] = true;
  auto& kit = source.automation[0];
  kit.setOptionLabel(0, "808");
  kit.setOptionLabel(1, "909");
  assert(kit.ensureCapacity(1));
  kit.nodeCount = 1;
  kit.nodes()[0] = {4, 1};
  kit.enabled = true;
  auto& target = dest.automation[0];
  assert(target.ensureCapacity(1));
  target.nodeCount = 1;
  target.nodes()[0] = {7, 0};
  dest.automation[1].enabled = true;
  assert(!drums.canPaste());
  drums.copy(source);
  kit.nodes()[0].y = 0;
  kit.setOptionLabel(1, "606");
  assert(drums.paste(dest));
  assert(dest.voices[7].steps[10].hit && dest.accents[4]);
  assert(target.nodes()[0].y == 1 && target.enabled && target.nodeCount == 1);
  assert(std::string(target.optionLabelAt(1)) == "909");
  assert(!dest.automation[1].enabled);
  dest.automation[2].enabled = true;
  assert(drums.undo(dest));
  assert(!dest.voices[7].steps[10].hit && !dest.accents[4]);
  assert(target.nodes()[0].x == 7 && !target.enabled && !target.optionCount);
  assert(dest.automation[1].enabled && dest.automation[2].enabled);
  assert(drums.paste(dest));
  target.nodes()[0].x = 10;
  assert(drums.undo(dest) && target.nodes()[0].x == 10);
  // A full automation pool must not allow a partial paste or consume Undo.
  DrumPatternSet empty{};
  History<DrumPatternSet> full;
  full.copy(source);
  AutomationLane reservations[kAutomationPoolNodes / 4];
  for (auto& lane : reservations) {
    if (!lane.ensureCapacity(4)) break;
  }
  assert(!full.paste(empty));
  assert(!full.canUndo(empty) && !empty.voices[7].steps[10].hit);
  for (auto& lane : reservations) lane.clear();
  assert(full.paste(empty));
  assert(full.undo(empty));
  kit.clear();
  target.clear();
}

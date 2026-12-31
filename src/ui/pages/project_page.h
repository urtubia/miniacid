#pragma once

#include <memory>
#include "../ui_core.h"
#include "../ui_colors.h"
#include "../ui_utils.h"
#include "../components/button_component.h"

class ProjectPage : public IPage{
#ifdef __EMSCRIPTEN__
  friend class WasmUIState;
#endif
 public:
  ProjectPage(IGfx& gfx, MiniAcid& mini_acid, AudioGuard& audio_guard);
  void draw(IGfx& gfx) override;
  bool handleEvent(UIEvent& ui_event) override;
  const std::string & getTitle() const override;

 private:
  enum class DialogType { None = 0, Load, SaveAs };
  enum class DialogFocus { List = 0, Cancel };
  enum class SaveDialogFocus { Input = 0, Randomize, Save, Cancel };

  void refreshScenes();
  void openLoadDialog();
  void openSaveDialog();
  void closeDialog();
  void moveSelection(int delta);
  bool loadSceneAtSelection();
  void ensureSelectionVisible(int visibleRows);
  void randomizeSaveName();
  bool saveCurrentScene();
  bool createNewScene();
  bool handleSaveDialogInput(char key);
  void withAudioGuard(const std::function<void()>& fn);

  IGfx& gfx_;
  MiniAcid& mini_acid_;
  AudioGuard& audio_guard_;
  DialogType dialog_type_;
  DialogFocus dialog_focus_;
  SaveDialogFocus save_dialog_focus_;
  int selection_index_;
  int scroll_offset_;
  std::vector<std::string> scenes_;
  std::string save_name_;

  // Main page buttons
  std::shared_ptr<ButtonComponent> btn_load_;
  std::shared_ptr<ButtonComponent> btn_save_as_;
  std::shared_ptr<ButtonComponent> btn_new_;

  // Load dialog buttons
  std::shared_ptr<ButtonComponent> dialog_cancel_;

  // Save dialog buttons
  std::shared_ptr<ButtonComponent> dialog_randomize_;
  std::shared_ptr<ButtonComponent> dialog_save_;
  std::shared_ptr<ButtonComponent> dialog_save_cancel_;
};

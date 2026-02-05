#pragma once

#include <map>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "../scene_storage.h"

class SceneStorageJuce : public SceneStorage {
public:
  SceneStorageJuce(juce::File baseDirectory, bool persistToDisk = true);

  void initializeStorage() override;
  bool readScene(std::string& out) override;
  bool writeScene(const std::string& data) override;
  bool readScene(SceneManager& manager) override;
  bool writeScene(const SceneManager& manager) override;
  std::vector<std::string> getAvailableSceneNames() const override;
  std::string getCurrentSceneName() const override;
  bool setCurrentSceneName(const std::string& name) override;

  std::string exportCurrentSceneJson() const;
  bool importCurrentSceneJson(const std::string& json);

private:
  static constexpr const char* kDefaultSceneName = "miniacid_scene";

  std::string normalizeSceneName(const std::string& name) const;
  juce::File sceneFileForName(const std::string& name) const;
  juce::File currentSceneNameFile() const;
  void loadStoredSceneName();
  bool persistCurrentSceneName() const;
  void loadScenesFromDisk();

  juce::File baseDirectory_;
  bool persistToDisk_ = true;
  std::string currentSceneName_ = kDefaultSceneName;
  mutable std::map<std::string, std::string> sceneData_;
};

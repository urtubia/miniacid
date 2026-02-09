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
  juce::File workingDirectory() const;

private:
  static constexpr const char* kDefaultSceneName = "miniacid_scene";

  struct SceneRevision {
    juce::int64 modifiedMillis = -1;
    juce::int64 sizeBytes = -1;

    bool operator==(const SceneRevision& other) const {
      return modifiedMillis == other.modifiedMillis && sizeBytes == other.sizeBytes;
    }
    bool operator!=(const SceneRevision& other) const { return !(*this == other); }
  };

  std::string normalizeSceneName(const std::string& name) const;
  juce::File sceneFileForName(const std::string& name) const;
  juce::File currentSceneNameFile() const;
  SceneRevision revisionForFile(const juce::File& file) const;
  bool hasExternalConflict(const std::string& name, const juce::File& file, SceneRevision currentRevision);
  bool writeSceneFileAtomically(const juce::File& target, const std::string& data) const;
  void loadStoredSceneName();
  bool persistCurrentSceneName();
  void loadScenesFromDisk(bool clearExisting);

  juce::File baseDirectory_;
  bool persistToDisk_ = true;
  std::string currentSceneName_ = kDefaultSceneName;
  mutable std::map<std::string, std::string> sceneData_;
  std::map<std::string, SceneRevision> knownRevisions_;
  std::map<std::string, SceneRevision> pendingConflictRevisions_;
};

#include "scene_storage_juce.h"

#include <algorithm>

#include "../scenes.h"

namespace {
constexpr const char* kSceneExtension = ".json";
constexpr const char* kSceneNameFile = "miniacid_scene_name.txt";
}

SceneStorageJuce::SceneStorageJuce(juce::File baseDirectory, bool persistToDisk)
    : baseDirectory_(std::move(baseDirectory)), persistToDisk_(persistToDisk) {}

void SceneStorageJuce::initializeStorage() {
  if (persistToDisk_) {
    baseDirectory_.createDirectory();
    loadStoredSceneName();
    loadScenesFromDisk(true);
  }
}

std::string SceneStorageJuce::normalizeSceneName(const std::string& name) const {
  std::string cleaned = name;
  if (cleaned.empty()) cleaned = kDefaultSceneName;

  if (cleaned.size() > 5 && cleaned.compare(cleaned.size() - 5, 5, ".json") == 0) {
    cleaned.resize(cleaned.size() - 5);
  }

  juce::String s(cleaned);
  s = s.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_ ");
  s = s.trim();
  if (s.isEmpty()) s = kDefaultSceneName;
  return s.toStdString();
}

juce::File SceneStorageJuce::sceneFileForName(const std::string& name) const {
  return baseDirectory_.getChildFile(normalizeSceneName(name) + kSceneExtension);
}

juce::File SceneStorageJuce::currentSceneNameFile() const {
  return baseDirectory_.getChildFile(kSceneNameFile);
}

SceneStorageJuce::SceneRevision SceneStorageJuce::revisionForFile(const juce::File& file) const {
  if (!file.existsAsFile()) return {};
  SceneRevision revision;
  revision.modifiedMillis = file.getLastModificationTime().toMilliseconds();
  revision.sizeBytes = file.getSize();
  return revision;
}

bool SceneStorageJuce::hasExternalConflict(const std::string& name,
                                           const juce::File& file,
                                           SceneRevision currentRevision) {
  auto knownIt = knownRevisions_.find(name);
  if (knownIt == knownRevisions_.end()) return false;
  if (knownIt->second == currentRevision) return false;

  // Two-step overwrite confirmation: first conflicting save fails, second one with
  // unchanged external revision succeeds as an explicit overwrite.
  auto pendingIt = pendingConflictRevisions_.find(name);
  if (pendingIt != pendingConflictRevisions_.end() && pendingIt->second == currentRevision) {
    pendingConflictRevisions_.erase(pendingIt);
    return false;
  }

  (void)file;
  pendingConflictRevisions_[name] = currentRevision;
  return true;
}

bool SceneStorageJuce::writeSceneFileAtomically(const juce::File& target, const std::string& data) const {
  juce::TemporaryFile temp(target);
  juce::File tempFile = temp.getFile();
  if (!tempFile.replaceWithText(juce::String::fromUTF8(data.c_str()))) return false;
  return temp.overwriteTargetFileWithTemporary();
}

void SceneStorageJuce::loadStoredSceneName() {
  auto sceneNameFile = currentSceneNameFile();
  if (!sceneNameFile.existsAsFile()) return;

  const auto stored = sceneNameFile.loadFileAsString().trim();
  if (stored.isNotEmpty()) {
    currentSceneName_ = normalizeSceneName(stored.toStdString());
  }
}

bool SceneStorageJuce::persistCurrentSceneName() {
  if (!persistToDisk_) return true;
  auto nameFile = currentSceneNameFile();
  return writeSceneFileAtomically(nameFile, currentSceneName_);
}

void SceneStorageJuce::loadScenesFromDisk(bool clearExisting) {
  if (!persistToDisk_ || !baseDirectory_.exists()) return;
  if (clearExisting) {
    sceneData_.clear();
  }

  juce::Array<juce::File> files;
  baseDirectory_.findChildFiles(files, juce::File::findFiles, false, "*.json");
  for (const auto& file : files) {
    const auto sceneName = normalizeSceneName(file.getFileNameWithoutExtension().toStdString());
    const auto json = file.loadFileAsString().toStdString();
    if (!json.empty()) {
      sceneData_[sceneName] = json;
      if (knownRevisions_.find(sceneName) == knownRevisions_.end()) {
        knownRevisions_[sceneName] = revisionForFile(file);
      }
    }
  }
}

bool SceneStorageJuce::readScene(std::string& out) {
  const auto name = normalizeSceneName(currentSceneName_);

  if (persistToDisk_) {
    auto file = sceneFileForName(name);
    if (file.existsAsFile()) {
      auto json = file.loadFileAsString().toStdString();
      if (!json.empty()) {
        sceneData_[name] = json;
        knownRevisions_[name] = revisionForFile(file);
        pendingConflictRevisions_.erase(name);
        out = json;
        return true;
      }
    }
  }

  auto it = sceneData_.find(name);
  if (it == sceneData_.end() || it->second.empty()) return false;
  out = it->second;
  return true;
}

bool SceneStorageJuce::writeScene(const std::string& data) {
  const auto name = normalizeSceneName(currentSceneName_);
  currentSceneName_ = name;

  sceneData_[name] = data;
  if (!persistCurrentSceneName()) return false;
  if (!persistToDisk_) return true;

  juce::File file = sceneFileForName(name);
  SceneRevision currentRevision = revisionForFile(file);
  if (hasExternalConflict(name, file, currentRevision)) {
    return false;
  }

  if (!writeSceneFileAtomically(file, data)) return false;

  knownRevisions_[name] = revisionForFile(file);
  pendingConflictRevisions_.erase(name);
  return true;
}

bool SceneStorageJuce::readScene(SceneManager& manager) {
  std::string serialized;
  if (!readScene(serialized)) return false;
  return manager.loadScene(serialized);
}

bool SceneStorageJuce::writeScene(const SceneManager& manager) {
  std::string out;
  if (!manager.writeSceneJson(out)) return false;
  return writeScene(out);
}

std::vector<std::string> SceneStorageJuce::getAvailableSceneNames() const {
  const_cast<SceneStorageJuce*>(this)->loadScenesFromDisk(true);

  std::vector<std::string> names;
  names.reserve(sceneData_.size() + 1);

  for (const auto& [name, _] : sceneData_) {
    names.push_back(name);
  }

  if (std::find(names.begin(), names.end(), currentSceneName_) == names.end()) {
    names.push_back(currentSceneName_);
  }

  std::sort(names.begin(), names.end());
  names.erase(std::unique(names.begin(), names.end()), names.end());
  return names;
}

std::string SceneStorageJuce::getCurrentSceneName() const {
  return currentSceneName_;
}

bool SceneStorageJuce::setCurrentSceneName(const std::string& name) {
  currentSceneName_ = normalizeSceneName(name);
  return persistCurrentSceneName();
}

std::string SceneStorageJuce::exportCurrentSceneJson() const {
  const auto name = normalizeSceneName(currentSceneName_);
  auto it = sceneData_.find(name);
  if (it == sceneData_.end()) return {};
  return it->second;
}

bool SceneStorageJuce::importCurrentSceneJson(const std::string& json) {
  if (json.empty()) return false;
  return writeScene(json);
}

juce::File SceneStorageJuce::workingDirectory() const {
  return baseDirectory_;
}

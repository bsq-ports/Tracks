#include "AssociatedData.h"
#include "THooks.h"
#include "TLogger.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "custom-types/shared/delegate.hpp"
#include "Zenject/DiContainer.hpp"

#include "Animation/GameObjectTrackController.hpp"

#include "GlobalNamespace/GameplayCoreInstaller.hpp"
#include "GlobalNamespace/GameplayCoreSceneSetupData.hpp"
#include "GlobalNamespace/PlayerSpecificSettings.hpp"
#include "GlobalNamespace/ColorScheme.hpp"
#include "GlobalNamespace/PlayerTransforms.hpp"
#include "GlobalNamespace/ScoreController.hpp"
#include "GlobalNamespace/IGameEnergyCounter.hpp"
#include "GlobalNamespace/ComboController.hpp"
#include "GlobalNamespace/RelativeScoreAndImmediateRankCounter.hpp"
#include "GlobalNamespace/GameSongController.hpp"
#include "GlobalNamespace/AudioTimeSyncController.hpp"
#include "GlobalNamespace/BeatmapObjectSpawnController.hpp"
#include "GlobalNamespace/PlayerHeightDetector.hpp"
#include "GlobalNamespace/VariableMovementDataProvider.hpp"
#include "GlobalNamespace/PlayerVRControllersManager.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/AudioClip.hpp"
#include "System/Action_1.hpp"
#include "System/Action_2.hpp"

#include "Animation/PointDefinition.h"
#include "bindings.h"

#include <array>
#include <string_view>

using namespace CustomJSONData;
using namespace GlobalNamespace;
using namespace UnityEngine;

// i hate this
static SafePtr<CustomBeatmapData> tempCustomBeatmap;
static SafePtr<PlayerSpecificSettings> tempPlayerSpecificSettings;
static SafePtr<VariableMovementDataProvider> tempVariableMovementDataProvider;
static SafePtr<PlayerVRControllersManager> tempPlayerVRControllersManager;

MAKE_HOOK_MATCH(GameplayCoreInstaller_InstallBindings, &GlobalNamespace::GameplayCoreInstaller::InstallBindings, void,
                GlobalNamespace::GameplayCoreInstaller* self) {

  GameplayCoreInstaller_InstallBindings(self);

  tempCustomBeatmap = nullptr;
  tempPlayerSpecificSettings = nullptr;
  tempVariableMovementDataProvider = nullptr;
  tempPlayerVRControllersManager = nullptr;

  auto colorScheme = self->_sceneSetupData->colorScheme;
  auto beatmap = self->_sceneSetupData->get_transformedBeatmapData();
  auto customBeatmapOpt = il2cpp_utils::try_cast<CustomJSONData::CustomBeatmapData>(beatmap);

  if (!customBeatmapOpt.has_value()) return;
  auto customBeatmap = tempCustomBeatmap = customBeatmapOpt.value();
  auto const& beatmapAD = TracksAD::getBeatmapAD(customBeatmap->customData);

  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  baseProviderContext->SetFloatValue("baseSongLength", self->_sceneSetupData->songAudioClip ?
                                                       self->_sceneSetupData->songAudioClip->length : 0);
  baseProviderContext->SetFloatValue("baseMultiplier", 1);
  baseProviderContext->SetFloatValue("baseRelativeScore", 1);
  baseProviderContext->SetFloatValue("baseEnergy", 0.5);

  auto playerSpecificSettings = tempPlayerSpecificSettings = self->_sceneSetupData->playerSpecificSettings;
  if (!playerSpecificSettings->_automaticPlayerHeight)
    baseProviderContext->SetFloatValue("basePlayerHeight", playerSpecificSettings->playerHeight);

  tempVariableMovementDataProvider = self->Container->Resolve<VariableMovementDataProvider*>();
  tempPlayerVRControllersManager = self->Container->Resolve<PlayerVRControllersManager*>();

  bool leftHanded = self->_sceneSetupData->playerSpecificSettings->leftHanded;

  auto const color = [](UnityEngine::Color const& c) { return TracksAD::MakeVec4({ c.r, c.g, c.b, c.a }); };

  static constexpr std::array<std::string_view, 11> colorNames = {
    "baseEnvironmentColor0", "baseEnvironmentColor0Boost", "baseEnvironmentColor1", "baseEnvironmentColor1Boost",
    "baseEnvironmentColorW", "baseEnvironmentColorWBoost", "baseNote0Color",        "baseNote1Color",
    "baseObstaclesColor",    "baseSaberAColor",            "baseSaberBColor",
  };
  std::array<Tracks::ffi::WrapBaseValue, colorNames.size()> const colorValues = {
    color(colorScheme->environmentColor0),
    color(colorScheme->environmentColor0Boost),
    color(colorScheme->environmentColor1),
    color(colorScheme->environmentColor1Boost),
    color(colorScheme->environmentColorW),
    color(colorScheme->environmentColorWBoost),
    color(leftHanded ? colorScheme->saberBColor : colorScheme->saberAColor),
    color(leftHanded ? colorScheme->saberAColor : colorScheme->saberBColor),
    color(colorScheme->obstaclesColor),
    color(colorScheme->saberAColor),
    color(colorScheme->saberBColor),
  };
  baseProviderContext->SetBaseValues(colorNames, colorValues);
}

MAKE_HOOK_MATCH(PlayerTransforms_Update, &GlobalNamespace::PlayerTransforms::Update, void,
                GlobalNamespace::PlayerTransforms* self) {
  PlayerTransforms_Update(self);

  if (!tempCustomBeatmap || !tempPlayerVRControllersManager) {
    return;
  }

  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);

  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  auto head = self->_headTransform;
  auto leftHand = tempPlayerVRControllersManager->leftHandVRController->transform;
  auto rightHand = tempPlayerVRControllersManager->rightHandVRController->transform;

  static constexpr std::array<std::string_view, 15> names = {
    "baseHeadLocalPosition",      "baseHeadLocalRotation",      "baseHeadLocalScale",
    "baseHeadPosition",           "baseHeadRotation",           "baseLeftHandLocalPosition",
    "baseLeftHandLocalRotation",  "baseLeftHandLocalScale",     "baseLeftHandPosition",
    "baseLeftHandRotation",       "baseRightHandLocalPosition", "baseRightHandLocalRotation",
    "baseRightHandLocalScale",    "baseRightHandPosition",      "baseRightHandRotation",
  };
  // one FFI call per frame instead of one per value
  std::array<Tracks::ffi::WrapBaseValue, names.size()> const values = {
    TracksAD::MakeVec3(head->localPosition),      TracksAD::MakeQuat(head->localRotation),
    TracksAD::MakeVec3(head->localScale),         TracksAD::MakeVec3(head->position),
    TracksAD::MakeQuat(head->rotation),           TracksAD::MakeVec3(leftHand->localPosition),
    TracksAD::MakeQuat(leftHand->localRotation),  TracksAD::MakeVec3(leftHand->localScale),
    TracksAD::MakeVec3(leftHand->position),       TracksAD::MakeQuat(leftHand->rotation),
    TracksAD::MakeVec3(rightHand->localPosition), TracksAD::MakeQuat(rightHand->localRotation),
    TracksAD::MakeVec3(rightHand->localScale),    TracksAD::MakeVec3(rightHand->position),
    TracksAD::MakeQuat(rightHand->rotation),
  };
  baseProviderContext->SetBaseValues(names, values);
}

MAKE_HOOK_MATCH(ScoreController_Start, &GlobalNamespace::ScoreController::Start, void,
                GlobalNamespace::ScoreController* self) {
  ScoreController_Start(self);

  if (!tempCustomBeatmap)
    return;
  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);
  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  self->add_scoreDidChangeEvent(custom_types::MakeDelegate<System::Action_2<int, int>*>(std::function<void(int, int)>(
    [self, baseProviderContext](int multipliedScore, int modifiedScore){
      static constexpr std::array<std::string_view, 4> names = {
        "baseMultipliedScore",
        "baseModifiedScore",
        "baseImmediateMaxPossibleMultipliedScore",
        "baseImmediateMaxPossibleModifiedScore",
      };
      std::array const values = {
        TracksAD::MakeFloat(multipliedScore),
        TracksAD::MakeFloat(modifiedScore),
        TracksAD::MakeFloat(self->immediateMaxPossibleMultipliedScore),
        TracksAD::MakeFloat(self->immediateMaxPossibleModifiedScore),
      };
      baseProviderContext->SetBaseValues(names, values);
    }
  )));

  self->add_multiplierDidChangeEvent(custom_types::MakeDelegate<System::Action_2<int, float>*>(std::function<void(int, float)>(
    [baseProviderContext](int multiplier, float normalizedProgress){
      baseProviderContext->SetFloatValue("baseMultiplier", multiplier);
    }
  )));

  self->_gameEnergyCounter->add_gameEnergyDidChangeEvent(custom_types::MakeDelegate<System::Action_1<float>*>(std::function<void(float)>(
    [baseProviderContext](float energy){
      baseProviderContext->SetFloatValue("baseEnergy", energy);
    }
  )));
}

MAKE_HOOK_MATCH(ComboController_Start, &GlobalNamespace::ComboController::Start, void,
                GlobalNamespace::ComboController* self) {
  ComboController_Start(self);

  if (!tempCustomBeatmap)
    return;
  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);
  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  self->add_comboDidChangeEvent(custom_types::MakeDelegate<System::Action_1<int>*>(std::function<void(int)>(
    [baseProviderContext](int combo){
      baseProviderContext->SetFloatValue("baseCombo", combo);
    })));
}

MAKE_HOOK_MATCH(RelativeScoreAndImmediateRankCounter_UpdateRelativeScoreAndImmediateRank,
                &GlobalNamespace::RelativeScoreAndImmediateRankCounter::UpdateRelativeScoreAndImmediateRank,
                void, GlobalNamespace::RelativeScoreAndImmediateRankCounter* self,
                int score, int modifiedScore, int maxPossibleScore, int maxPossibleModifiedScore) {
  RelativeScoreAndImmediateRankCounter_UpdateRelativeScoreAndImmediateRank(
      self, score, modifiedScore, maxPossibleScore, maxPossibleModifiedScore);

  if (!tempCustomBeatmap)
    return;
  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);
  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  baseProviderContext->SetFloatValue("baseRelativeScore", self->relativeScore);
}

MAKE_HOOK_MATCH(GameSongController_LateUpdate, &GlobalNamespace::GameSongController::LateUpdate, void,
                GlobalNamespace::GameSongController* self) {
  GameSongController_LateUpdate(self);

  if (self->_songDidFinish)
    return;

  if (!tempCustomBeatmap)
    return;
  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);
  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  if (!tempVariableMovementDataProvider) {
    baseProviderContext->SetFloatValue("baseSongTime", self->_audioTimeSyncController->_songTime);
    return;
  }

  static constexpr std::array<std::string_view, 3> names = {
    "baseSongTime",
    "baseNoteJumpMovementSpeed",
    "baseJumpDistance",
  };
  std::array const values = {
    TracksAD::MakeFloat(self->_audioTimeSyncController->_songTime),
    TracksAD::MakeFloat(tempVariableMovementDataProvider->noteJumpSpeed),
    TracksAD::MakeFloat(tempVariableMovementDataProvider->jumpDistance),
  };
  baseProviderContext->SetBaseValues(names, values);
}

MAKE_HOOK_MATCH(BeatmapObjectSpawnController_Start2, &GlobalNamespace::BeatmapObjectSpawnController::Start, void,
                GlobalNamespace::BeatmapObjectSpawnController* self) {
  BeatmapObjectSpawnController_Start2(self);

  if (!tempCustomBeatmap)
    return;
  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);
  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  baseProviderContext->SetFloatValue("baseNoteJumpStartBeatOffset", self->_initData->noteJumpValue);
}

MAKE_HOOK_MATCH(PlayerHeightDetector_LateUpdate, &GlobalNamespace::PlayerHeightDetector::LateUpdate, void,
                GlobalNamespace::PlayerHeightDetector* self) {
  PlayerHeightDetector_LateUpdate(self);

  if (!tempCustomBeatmap)
    return;
  auto const& beatmapAD = TracksAD::getBeatmapAD(tempCustomBeatmap->customData);
  auto baseProviderContext = beatmapAD.GetBaseProviderContext();

  baseProviderContext->SetFloatValue("basePlayerHeight", self->playerHeight);
}

void InstallBaseProviderHooks() {
  auto logger = Paper::ConstLoggerContext("Tracks | InstallBaseProviderHooks");
  INSTALL_HOOK(logger, GameplayCoreInstaller_InstallBindings);
  INSTALL_HOOK(logger, PlayerTransforms_Update);
  INSTALL_HOOK(logger, ScoreController_Start);
  INSTALL_HOOK(logger, ComboController_Start);
  INSTALL_HOOK(logger, RelativeScoreAndImmediateRankCounter_UpdateRelativeScoreAndImmediateRank);
  INSTALL_HOOK(logger, GameSongController_LateUpdate);
  INSTALL_HOOK(logger, BeatmapObjectSpawnController_Start2);
  INSTALL_HOOK(logger, PlayerHeightDetector_LateUpdate)
}

TInstallHooks(InstallBaseProviderHooks)
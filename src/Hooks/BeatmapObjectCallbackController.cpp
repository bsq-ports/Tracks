#include "Animation/Events.h"
#include "Animation/GameObjectTrackController.hpp"
#include "AssociatedData.h"
#include "StaticHolders.hpp"
#include "THooks.h"
#include "GlobalNamespace/BeatmapCallbacksController.hpp"
#include "GlobalNamespace/BeatmapCallbacksUpdater.hpp"
#include "GlobalNamespace/BpmController.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/WaitForEndOfFrame.hpp"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "custom-types/shared/coroutine.hpp"

#include <unordered_set>

using namespace GlobalNamespace;

SafePtr<BpmController> TracksStatic::bpmController;

namespace {
std::unordered_set<BeatmapCallbacksController*> activeControllers;

custom_types::Helpers::Coroutine updatePathAnimations(SafePtr<BeatmapCallbacksController> controller) {
  IL2CPP_CATCH_HANDLER(while (activeControllers.contains(controller.ptr())) {
    Events::UpdateCoroutines(controller.ptr());
    co_yield nullptr;
  })
}

custom_types::Helpers::Coroutine updateAnimateTracks(SafePtr<BeatmapCallbacksController> controller) {
  SafePtr<UnityEngine::WaitForEndOfFrame> endOfFrame(UnityEngine::WaitForEndOfFrame::New_ctor());
  IL2CPP_CATCH_HANDLER(while (true) {
    co_yield reinterpret_cast<custom_types::Helpers::enumeratorT>(endOfFrame.ptr());
    if (!activeControllers.contains(controller.ptr())) co_return;
    Events::UpdateAnimateTrackCoroutines(controller.ptr());
  })
}
} // namespace

MAKE_HOOK_MATCH(BeatmapObjectCallbackController_Start, &BeatmapCallbacksController::ManualUpdate, void,
                BeatmapCallbacksController* self, float songTime) {
  BeatmapObjectCallbackController_Start(self, songTime);
  if (activeControllers.contains(self)) return;

  auto beatmap = il2cpp_utils::try_cast<CustomJSONData::CustomBeatmapData>(self->_beatmapData);
  if (!beatmap || !beatmap.value()->customData) return;

  for (auto* updater : UnityEngine::Resources::FindObjectsOfTypeAll<BeatmapCallbacksUpdater*>()) {
    if (updater->_beatmapCallbacksController != self || !updater->get_isActiveAndEnabled()) continue;

    Tracks::GameObjectTrackController::LeftHanded = TracksAD::getBeatmapAD(beatmap.value()->customData).leftHanded;
    activeControllers.insert(self);
    using custom_types::Helpers::CoroutineHelper;
    auto* endOfFrame = updater->StartCoroutine(CoroutineHelper::New(updateAnimateTracks(self)));
    if (!endOfFrame || !updater->StartCoroutine(CoroutineHelper::New(updatePathAnimations(self)))) {
      if (endOfFrame) updater->StopCoroutine(endOfFrame);
      activeControllers.erase(self);
    }
    return;
  }
}

MAKE_HOOK_MATCH(BeatmapCallbacksController_Dispose, &BeatmapCallbacksController::Dispose, void,
                BeatmapCallbacksController* self) {
  activeControllers.erase(self);
  BeatmapCallbacksController_Dispose(self);
}

MAKE_HOOK_FIND_INSTANCE(BpmController_ctor, classof(BpmController*), ".ctor", void, BpmController* self,
                        BpmController::InitData* initData, BeatmapCallbacksController* beatmapCallbacksController) {
  BpmController_ctor(self, initData, beatmapCallbacksController);
  TracksStatic::bpmController = self;
}

void InstallBeatmapObjectCallbackControllerHooks() {
  auto logger = Paper::ConstLoggerContext("Tracks | InstallBeatmapObjectCallbackControllerHooks");
  INSTALL_HOOK(logger, BeatmapObjectCallbackController_Start);
  INSTALL_HOOK(logger, BeatmapCallbacksController_Dispose);
  INSTALL_HOOK(logger, BpmController_ctor);
}
TInstallHooks(InstallBeatmapObjectCallbackControllerHooks)

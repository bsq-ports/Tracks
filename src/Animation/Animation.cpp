#include "Animation/Animation.h"
#include "Animation/PointDefinition.h"
#include "AssociatedData.h"
#include "TLogger.h"
#include <memory>

using namespace TracksAD;

namespace Animation {

/// Try to get point definition from beatmap associated data
std::optional<PointDefinitionW> ParsePointData(BeatmapAssociatedData& beatmapAD, rapidjson::Value const& value,
                                               Tracks::ffi::WrapBaseValueType type) {
  switch (value.GetType()) {
  case rapidjson::kNullType:
    return std::nullopt;
    // refers to a PointDefinition that is associated by name
  case rapidjson::kStringType: {
    std::string_view id(value.GetString(), value.GetStringLength());

    // look for point def by id
    auto it = beatmapAD.pointDefinitions.find(std::pair(std::string(id), type));
    if (it != beatmapAD.pointDefinitions.end()) {
      return it->second;
    }

    auto itr = beatmapAD.pointDefinitionsJSON.find(id);
    if (itr == beatmapAD.pointDefinitionsJSON.end()) {
      TLogger::Logger.warn("Could not find point definition {}", id);
      return std::nullopt;
    }

    TLogger::Logger.fmtLog<Paper::LogLevel::INF>("Using point definition {} {}", id, (int)type);
    auto pointData = PointDefinitionW::Parse(*itr->second, type, beatmapAD.GetBaseProviderContext());
    if (pointData) beatmapAD.AddPointDefinition(id, *pointData);
    return pointData;
  }
    // is a point object, parse
  default: {
    auto pointData = PointDefinitionW::Parse(value, type, beatmapAD.GetBaseProviderContext());
    if (pointData) beatmapAD.AddPointDefinition(std::nullopt, *pointData);
    return pointData;
  }
  }
}

std::optional<PointDefinitionW> ParsePointData(BeatmapAssociatedData& beatmapAD, rapidjson::Value const& customData,
                                               std::string_view customDataKey, Tracks::ffi::WrapBaseValueType type) {
  auto customDataItr = customData.FindMember(rapidjson::StringRef(customDataKey.data(), customDataKey.size()));
  if (customDataItr == customData.MemberEnd()) {
    return std::nullopt;
  }

  return ParsePointData(beatmapAD, customDataItr->value, type);
}

} // namespace Animation

#include "AssociatedData.h"
#include "Animation/Animation.h"
#include "Animation/PointDefinition.h"
#include "Animation/Track.h"
#include "bindings.h"
#include "custom-json-data/shared/CustomBeatmapData.h"
#include "TLogger.h"
#include "sv/small_vector.h"

#include <span>

using namespace TracksAD;

namespace TracksAD {

BeatmapObjectAssociatedData& getAD(CustomJSONData::JSONWrapper* customData) {
  std::any& ad = customData->associatedData['T'];
  if (!ad.has_value()) ad = std::make_any<BeatmapObjectAssociatedData>();
  return std::any_cast<BeatmapObjectAssociatedData&>(ad);
}

BeatmapAssociatedData& getBeatmapAD(CustomJSONData::JSONWrapper* customData) {
  std::any& ad = customData->associatedData['T'];
  if (!ad.has_value()) ad = std::make_any<BeatmapAssociatedData>();
  return std::any_cast<BeatmapAssociatedData&>(ad);
}

::CustomEventAssociatedData& getEventAD(CustomJSONData::CustomEventData const* customEvent) {
  std::any& ad = customEvent->customData->associatedData['T'];
  if (!ad.has_value()) ad = std::make_any<CustomEventAssociatedData>();
  return std::any_cast<CustomEventAssociatedData&>(ad);
}

inline bool IsStringProperties(std::string_view n) {
  using namespace TracksAD::Constants;
  return n != V2_TRACK && n != V2_DURATION && n != V2_EASING && n != TRACK && n != DURATION && n != EASING &&
         n != REPEAT;
}

/// `name` must be NUL-terminated.
PropertyId toPropertyId(std::string_view name) {
  auto propName = Tracks::ffi::string_to_property_name(name.data());

  if (propName != Tracks::ffi::PropertyNames::UnknownPropertyName) {
    return propName;
  }
  return std::string(name);
}

/// The returned value borrows the string held by `propertyId`.
Tracks::ffi::CEventType makeEventType(Tracks::ffi::CEventTypeEnum type, PropertyId const& propertyId) {
  if (auto const* name = std::get_if<std::string>(&propertyId)) {
    return {
      .ty = type,
      .property_id = { .property_str = name->c_str() },
      .property_id_type = Tracks::ffi::CEventPropertyIdType::CString,
    };
  }

  return {
    .ty = type,
    .property_id = { .property_name = std::get<Tracks::ffi::PropertyNames>(propertyId) },
    .property_id_type = Tracks::ffi::CEventPropertyIdType::PropertyName,
  };
}

float getFloat(rapidjson::Value const& value) {
  switch (value.GetType()) {
  case rapidjson::kStringType:
    return std::stof(value.GetString());
  case rapidjson::kNumberType:
    return value.GetFloat();
  default:
    throw std::runtime_error(fmt::format("Expected a number or string, got JSON type {}", (int)value.GetType()));
  }
}

std::optional<Tracks::ffi::WrapBaseValueType> getPropertyType(TrackW const& track, std::string_view name,
                                                              bool isPath) {
  if (isPath) {
    if (auto property = track.GetPathProperty(name)) return property->GetType();
  } else {
    if (auto property = track.GetProperty(name)) return property->GetType();
  }
  return std::nullopt;
}

/// Builds one Rust event per (track, property) of the event.
void makeEvent(Tracks::ffi::CEventTypeEnum eventType, float eventTime, CustomEventAssociatedData& eventAD,
                BeatmapAssociatedData& beatmapAD, std::span<TrackW const> tracks,
                rapidjson::Value const& customData) {
  bool const isPath = eventType == Tracks::ffi::CEventTypeEnum::AssignPathAnimation;

  for (auto const& member : customData.GetObject()) {
    std::string_view name(member.name.GetString(), member.name.GetStringLength());
    if (!IsStringProperties(name)) continue;

    auto const propertyId = toPropertyId(name);
    auto const cEventType = makeEventType(eventType, propertyId);

    // 1. The value type belongs to the property, so resolve it and parse the point data once.
    std::optional<Tracks::ffi::WrapBaseValueType> type;
    for (auto const& track : tracks) {
      type = getPropertyType(track, name, isPath);
      if (type) break;
    }
    if (!type) {
      TLogger::Logger.warn("Could not find track {}property with name {}", isPath ? "path " : "", name);
      continue;
    }

    auto const pointData = Animation::ParsePointData(beatmapAD, member.value, *type);
    // An explicit null resets the property. A failed definition invalidates the whole event.
    if (!pointData && !member.value.IsNull()) {
      TLogger::Logger.warn("Skipping track event at {} s: invalid point definition for {}", eventTime, name);
      eventAD.rustEventData.clear();
      eventAD.type = EventType::unknown;
      return;
    }

    // 2. Add the property's event to every track.
    for (auto const& track : tracks) {
      Tracks::ffi::CEventData cEventData = {
        .raw_duration = eventAD.duration,
        .easing = eventAD.easing,
        .repeat = eventAD.repeat,
        .start_time = eventTime,
        .event_type = cEventType,
        .track_key = track.track,
        // null clears the property
        .point_data_ptr = pointData ? pointData->get() : nullptr,
      };

      try {
        eventAD.rustEventData.emplace_back(std::make_shared<EventDataW>(cEventData));
      } catch (std::exception const& e) {
        TLogger::Logger.error("Skipping {} on track {}: {}", name, track.GetName(), e.what());
      }
    }
  }
}

void LoadTrackEvent(CustomJSONData::CustomEventData* customEventData, TracksAD::BeatmapAssociatedData& beatmapAD,
                    bool v2) {
  auto typeHash = customEventData->typeHash;

#define TYPE_GET(jsonName, varName) static auto jsonNameHash_##varName = std::hash<std::string_view>()(jsonName);

  TYPE_GET("AnimateTrack", AnimateTrack)
  TYPE_GET("AssignPathAnimation", AssignPathAnimation)

  EventType type;
  if (typeHash == jsonNameHash_AnimateTrack) {
    type = EventType::animateTrack;
  } else if (typeHash == jsonNameHash_AssignPathAnimation) {
    type = EventType::assignPathAnimation;
  } else {
    return;
  }

  auto& eventAD = getEventAD(customEventData);

  if (eventAD.parsed) return;

  eventAD.parsed = true;

  if (!customEventData->customData->value) return;

  rapidjson::Value const& eventData = *customEventData->customData->value;

  eventAD.type = type;

  auto tracks = NEJSON::ReadOptionalTracks(
                    eventData, v2 ? TracksAD::Constants::V2_TRACK.data() : TracksAD::Constants::TRACK.data(), beatmapAD)
                    .value_or(TracksAD::TracksVector{});

  if (tracks.empty()) {
    TLogger::Logger.debug("Track object is not a string or array, why?");
    eventAD.type = EventType::unknown;
    return;
  }

  auto durationIt =
      eventData.FindMember((v2 ? TracksAD::Constants::V2_DURATION : TracksAD::Constants::DURATION).data());
  auto easingIt = eventData.FindMember((v2 ? TracksAD::Constants::V2_EASING : TracksAD::Constants::EASING).data());

  auto repeatIt = eventData.FindMember(TracksAD::Constants::REPEAT.data());

  eventAD.duration = durationIt != eventData.MemberEnd() ? getFloat(durationIt->value) : 0;
  eventAD.repeat = eventAD.duration > 0 && repeatIt != eventData.MemberEnd() ? repeatIt->value.GetInt() : 0;
  eventAD.easing = easingIt != eventData.MemberEnd() && easingIt->value.IsString()
                       ? FunctionFromStr(easingIt->value.GetString())
                       : Functions::EaseLinear;

  auto const cEventType = eventAD.type == EventType::animateTrack ? Tracks::ffi::CEventTypeEnum::AnimateTrack
                                                                  : Tracks::ffi::CEventTypeEnum::AssignPathAnimation;
  makeEvent(cEventType, customEventData->time, eventAD, beatmapAD, tracks, eventData);
}

void readBeatmapDataAD(CustomJSONData::CustomBeatmapData* beatmapData) {
  static auto* customObstacleDataClass = classof(CustomJSONData::CustomObstacleData*);
  static auto* customNoteDataClass = classof(CustomJSONData::CustomNoteData*);
  static auto* customSliderDataClass = classof(CustomJSONData::CustomSliderData*);

  BeatmapAssociatedData& beatmapAD = getBeatmapAD(beatmapData->customData);
  bool v2 = beatmapData->v2orEarlier;

  CJDLogger::Logger.fmtLog<Paper::LogLevel::INF>("Reading beatmap ad");
  Paper::Logger::Backtrace(CJDLogger::Logger.tag, 20);

  if (beatmapAD.valid) {
    return;
  }

  beatmapAD.v2 = v2;

  if (beatmapData->customData->value) {
    rapidjson::Value const& customData = *beatmapData->customData->value;

    PointDefinitionManager pointDataManager;
    auto pointDefinitionsIt =
        customData.FindMember(v2 ? Constants::V2_POINT_DEFINITIONS.data() : Constants::POINT_DEFINITIONS.data());

    if (pointDefinitionsIt != customData.MemberEnd()) {
      rapidjson::Value const& pointDefinitions = pointDefinitionsIt->value;
      if (v2) {
        for (rapidjson::Value::ConstValueIterator itr = pointDefinitions.Begin(); itr != pointDefinitions.End();
             itr++) {
          std::string pointName = (*itr)[Constants::V2_NAME.data()].GetString();
          CJDLogger::Logger.fmtLog<Paper::LogLevel::INF>("Added point {}", pointName);
          pointDataManager.AddPoint(pointName, (*itr)[Constants::V2_POINTS.data()]);
        }
      } else {
        for (auto const& [name, pointDataVal] : pointDefinitionsIt->value.GetObject()) {
          CJDLogger::Logger.fmtLog<Paper::LogLevel::INF>("Added point {}", name.GetString());
          pointDataManager.AddPoint(name.GetString(), pointDataVal);
        }
      }
    }
    TLogger::Logger.debug("Setting point definitions");
    beatmapAD.pointDefinitionsJSON = pointDataManager.pointData;
  }

  for (auto* beatmapObjectData : beatmapData->beatmapObjectDatas) {
    if (!beatmapObjectData) continue;

    CustomJSONData::JSONWrapper* customDataWrapper;
    if (beatmapObjectData->klass == customObstacleDataClass) {
      auto obstacleData = (CustomJSONData::CustomObstacleData*)beatmapObjectData;
      customDataWrapper = obstacleData->customData;
    } else if (beatmapObjectData->klass == customNoteDataClass) {
      auto noteData = (CustomJSONData::CustomNoteData*)beatmapObjectData;
      customDataWrapper = noteData->customData;
    } else if (beatmapObjectData->klass == customSliderDataClass) {
      auto sliderData = (CustomJSONData::CustomSliderData*)beatmapObjectData;
      customDataWrapper = sliderData->customData;
    } else {
      continue;
    }

    if (customDataWrapper->value) {
      rapidjson::Value const& customData = *customDataWrapper->value;
      BeatmapObjectAssociatedData& ad = getAD(customDataWrapper);
      TracksVector tracksAD =
          NEJSON::ReadOptionalTracks(customData, v2 ? Constants::V2_TRACK : Constants::TRACK, beatmapAD)
              .value_or(TracksVector{});

      ad.tracks = tracksAD;
    }
  }

  for (auto const& customEventData : beatmapData->customEventDatas) {
    if (!customEventData) continue;
    LoadTrackEvent(customEventData, beatmapAD, beatmapData->v2orEarlier);
  }

  beatmapAD.valid = true;
}

} // namespace TracksAD
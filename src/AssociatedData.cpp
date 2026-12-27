#include "AssociatedData.h"
#include "Animation/Animation.h"
#include "Animation/PointDefinition.h"
#include "Animation/Track.h"
#include "bindings.h"
#include "custom-json-data/shared/CustomBeatmapData.h"
#include "TLogger.h"
#include "sv/small_vector.h"
#include <optional>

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

PropertyId toPropertyId(std::string_view name) {
  using namespace Tracks::ffi;
  auto propName = Tracks::ffi::string_to_property_name(name.data());

  if (propName != PropertyNames::UnknownPropertyName) {
    return propName;
  }
  return std::string(name);
}

constexpr static float getFloat(rapidjson::Value const& value) {
  switch (value.GetType()) {
  case rapidjson::kStringType:
    return std::stof(value.GetString());
  case rapidjson::kNumberType:
    return value.GetFloat();
  default:
    throw std::runtime_error(&"Not valid type in JSON doc "[value.GetType()]);
  }
}

[[nodiscard]]
std::optional<sbo::small_vector<std::shared_ptr<EventDataW>, 1>>
makePathEvent(float eventTime, CustomEventAssociatedData const& eventAD, BeatmapAssociatedData& beatmapAD, TrackW track,
              rapidjson::Value const& customData) {
  sbo::small_vector<std::shared_ptr<EventDataW>, 1> events;

  for (auto const& member : customData.GetObject()) {
    char const* name = member.name.GetString();
    if (IsStringProperties(name)) {
      auto property = track.GetPathProperty(name);
      if (!property) {
        TLogger::Logger.warn("Could not find track path property with name {}", name);
        continue;
      }
      auto type = property.GetType();

      auto pointData = Animation::ParsePointData(beatmapAD, customData, name, type);
      // A null property resets it. A failed definition invalidates the event.
      if (!pointData && !member.value.IsNull()) return std::nullopt;

      auto propertyId = toPropertyId(name);
      auto propertyHandle = std::holds_alternative<std::string>(propertyId)
                                                  ? Tracks::ffi::CEventPropertyId{
                                                        .property_str = std::get<std::string>(propertyId).c_str(),
                                                    }
                                                  : Tracks::ffi::CEventPropertyId{
                                                        .property_name = std::get<Tracks::ffi::PropertyNames>(propertyId),
                                                    };

      auto eventType = Tracks::ffi::CEventType{
        .ty = Tracks::ffi::CEventTypeEnum::AssignPathAnimation,
        .property_id = propertyHandle,
        .property_id_type = std::holds_alternative<std::string>(propertyId)
                                ? Tracks::ffi::CEventPropertyIdType::CString
                                : Tracks::ffi::CEventPropertyIdType::PropertyName,
      };

      Tracks::ffi::CEventData cEventData = {
        .raw_duration = eventAD.duration,
        .easing = eventAD.easing,
        .repeat = eventAD.repeat,
        .start_time = eventTime,
        .event_type = eventType,
        .track_key = track.track,
        .point_data_ptr = pointData,
      };
      auto eventData = Tracks::ffi::event_data_to_rust(&cEventData);
      CRASH_UNLESS(eventData);
      events.emplace_back(std::make_shared<EventDataW>(eventData));
    }
  }

  return events;
}
[[nodiscard]]
std::optional<sbo::small_vector<std::shared_ptr<EventDataW>, 1>>
makeAnimateEvent(float eventTime, CustomEventAssociatedData const& eventAD, BeatmapAssociatedData& beatmapAD,
                 TrackW track, rapidjson::Value const& customData) {
  sbo::small_vector<std::shared_ptr<EventDataW>, 1> events;
  for (auto const& member : customData.GetObject()) {
    char const* name = member.name.GetString();
    if (!IsStringProperties(name)) {
      continue;
    }
    auto property = track.GetProperty(name);
    if (!property) {
      TLogger::Logger.warn("Could not find track property with name {}", name);

      continue;
    }
    auto type = property.GetType();

    auto pointData = Animation::ParsePointData(beatmapAD, customData, name, type);
    // A null property resets it. A failed definition invalidates the event.
    if (!pointData && !member.value.IsNull()) return std::nullopt;

    auto propertyId = toPropertyId(name);

    auto propertyHandle = std::holds_alternative<std::string>(propertyId)
                                                  ? Tracks::ffi::CEventPropertyId{
                                                        .property_str = std::get<std::string>(propertyId).c_str(),
                                                    }
                                                  : Tracks::ffi::CEventPropertyId{
                                                        .property_name = std::get<Tracks::ffi::PropertyNames>(propertyId),
                                                    };

    auto eventType = Tracks::ffi::CEventType{
      .ty = Tracks::ffi::CEventTypeEnum::AnimateTrack,
      .property_id = propertyHandle,
      .property_id_type = std::holds_alternative<std::string>(propertyId)
                              ? Tracks::ffi::CEventPropertyIdType::CString
                              : Tracks::ffi::CEventPropertyIdType::PropertyName,
    };

    Tracks::ffi::CEventData cEventData = {
      .raw_duration = eventAD.duration,
      .easing = eventAD.easing,
      .repeat = eventAD.repeat,
      .start_time = eventTime,
      .event_type = eventType,
      .track_key = track.track,
      .point_data_ptr = pointData,
    };

    auto eventData = Tracks::ffi::event_data_to_rust(&cEventData);
    CRASH_UNLESS(eventData);
    events.emplace_back(std::make_shared<EventDataW>(eventData));
  }

  return events;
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
  eventAD.easing =
      easingIt != eventData.MemberEnd() ? FunctionFromStr(easingIt->value.GetString()) : Functions::EaseLinear;

  auto makeEvent = type == EventType::animateTrack ? makeAnimateEvent : makePathEvent;
  for (auto const& track : tracks) {
    auto events = makeEvent(customEventData->time, eventAD, beatmapAD, track, eventData);
    if (!events) {
      TLogger::Logger.warn("Skipping '{}' at {} s: invalid point definition", customEventData->type,
                           customEventData->time);
      eventAD.rustEventData.clear();
      eventAD.type = EventType::unknown;
      return;
    }
    for (auto& event : *events) {
      eventAD.rustEventData.emplace_back(std::move(event));
    }
  }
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
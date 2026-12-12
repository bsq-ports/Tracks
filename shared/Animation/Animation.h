#pragma once
#include "PointDefinition.h"
#include "Easings.h"
#include "Track.h"

#include <functional>
#include <optional>
#include <ranges>
#include <span>
#include "../sv/small_vector.h"

#define TRACKS_LIST_OPERATE_MULTIPLE(target, list, op)                                                                 \
  if (!list.empty()) {                                                                                                 \
    target.emplace();                                                                                                  \
    for (auto const& i : list) {                                                                                       \
      target = *target op i;                                                                                           \
    }                                                                                                                  \
  }

namespace GlobalNamespace {
class BeatmapData;
}

namespace TracksAD {
struct BeatmapAssociatedData;
}

namespace Animation {

/// Per-track values. Most objects have very few tracks, so these stay on the stack.
template <typename T> using TrackValues = sbo::small_vector<T, 4>;

[[nodiscard]]
static auto getCurrentTime() {
  return Tracks::ffi::get_time();
}

/**
 * @brief Parse point definition from custom data. 3 possible cases:
 * 1. Point definition is a string, look up in beatmap associated data
 * 2. Point definition is an object/array, create new point definition from it
 * 3. Point definition is null/invalid, return nullopt
 *
 * Point definition is then cached in beatmap associated data
 *
 * @param beatmapAD The Beatmap context
 * @param customData the object containing the point data map e.g `{"_color": [[0,0], [1,1]]}` or `{"_position":
 * "pointDef"}`
 * @param customDataKey the key to look for in customData
 * @param type The type of the point definition e.g float, vec3, quat or vec4
 * @return the point definition, or nullopt if absent or invalid
 */
std::optional<PointDefinitionW> ParsePointData(TracksAD::BeatmapAssociatedData& beatmapAD,
                                               rapidjson::Value const& customData, std::string_view customDataKey,
                                               Tracks::ffi::WrapBaseValueType type);

/**
 * @brief Parse point definition from custom data. 3 possible cases:
 * 1. Point definition is a string, look up in beatmap associated data
 * 2. Point definition is an object/array, create new point definition from it
 * 3. Point definition is null/invalid, return nullopt
 *
 * Point definition is then cached in beatmap associated data
 *
 * @param beatmapAD The Beatmap context
 * @param value The object containing point data e.g. `[[0,0], [1,1]]` or `"pointDef"`
 * @param type The type of the point definition e.g float, vec3, quat or vec4
 * @return the point definition, or nullopt if absent or invalid
 */
std::optional<PointDefinitionW> ParsePointData(TracksAD::BeatmapAssociatedData& beatmapAD,
                                               rapidjson::Value const& value, Tracks::ffi::WrapBaseValueType type);

#pragma region track_utils

[[nodiscard]] static constexpr std::optional<NEVector::Vector3>
MirrorVectorNullable(std::optional<NEVector::Vector3> const& vector) {
  if (!vector) {
    return vector;
  }

  auto modifiedVector = *vector;
  modifiedVector.x *= -1;

  return modifiedVector;
}

[[nodiscard]] constexpr static std::optional<NEVector::Quaternion>
MirrorQuaternionNullable(std::optional<NEVector::Quaternion> const& quaternion) {
  if (!quaternion) {
    return quaternion;
  }

  auto modifiedVector = *quaternion;

  return NEVector::Quaternion(modifiedVector.x, modifiedVector.y * -1, modifiedVector.z * -1, modifiedVector.w);
}
#pragma region property_utils

// Conversion functions, defaulting on type mismatch
[[nodiscard]] constexpr static NEVector::Vector3 ToVector3(Tracks::ffi::WrapBaseValue const& val) {
  return TracksAD::As<NEVector::Vector3>(val).value_or(NEVector::Vector3{});
}

[[nodiscard]] constexpr static NEVector::Vector4 ToVector4(Tracks::ffi::WrapBaseValue const& val) {
  return TracksAD::As<NEVector::Vector4>(val).value_or(NEVector::Vector4{});
}

[[nodiscard]] constexpr static NEVector::Quaternion ToQuaternion(Tracks::ffi::WrapBaseValue const& val) {
  return TracksAD::As<NEVector::Quaternion>(val).value_or(NEVector::Quaternion{});
}

[[nodiscard]] constexpr static float ToFloat(Tracks::ffi::WrapBaseValue const& val) {
  return TracksAD::As<float>(val).value_or(0.0f);
}

/// Values of property `name` on each track that are set and were updated after `time`.
template <typename T>
[[nodiscard]] static TrackValues<T> getPropertiesAs(std::span<TrackW const> tracks, PropertyNames name,
                                                    TimeUnit time) {
  TrackValues<T> properties;
  properties.reserve(tracks.size());
  for (auto const& track : tracks) {
    auto property = track.GetPropertyNamed(name);
    if (!property) continue;
    auto value = property->GetValue();
    if (!value.value.has_value) continue;
    if (TimeUnit(value.last_updated) <= time) continue;
    if (auto converted = TracksAD::As<T>(value.value.value)) properties.push_back(*converted);
  }
  return properties;
}

/// Path property `name` of each track interpolated at `time`, skipping tracks without one.
template <typename T>
[[nodiscard]] static TrackValues<T> getPathPropertiesAs(std::span<TrackW const> tracks, PropertyNames name,
                                                        float time) {
  TrackValues<T> properties;
  properties.reserve(tracks.size());
  for (auto const& track : tracks) {
    if (auto value = track.InterpolatePathProperty<T>(name, time)) properties.push_back(*value);
  }
  return properties;
}

// Base versions that return WrapBaseValue
[[nodiscard]]
static TrackValues<Tracks::ffi::WrapBaseValue> getProperties(std::span<TrackW const> tracks, PropertyNames name,
                                                             TimeUnit time) {
  TrackValues<Tracks::ffi::WrapBaseValue> properties;
  properties.reserve(tracks.size());
  for (auto const& track : tracks) {
    auto property = track.GetPropertyNamed(name);
    if (!property) continue;
    auto value = property->GetValue();
    if (TimeUnit(value.last_updated) <= time) continue;
    if (!value.value.has_value) continue;
    properties.push_back(value.value.value);
  }
  return properties;
}

[[nodiscard]]
static TrackValues<Tracks::ffi::WrapBaseValue> getPathProperties(std::span<TrackW const> tracks, PropertyNames name,
                                                                 float time) {
  TrackValues<Tracks::ffi::WrapBaseValue> properties;
  properties.reserve(tracks.size());
  for (auto const& track : tracks) {
    auto property = track.GetPathPropertyNamed(name);
    if (!property) continue;
    if (auto value = property->Interpolate(time)) properties.push_back(*value);
  }
  return properties;
}

#define GENERATE_PROPERTY_GETTERS(ReturnType, Suffix)                                                                  \
  [[nodiscard]] static TrackValues<ReturnType> getProperties##Suffix(std::span<TrackW const> tracks,                   \
                                                                     PropertyNames name, TimeUnit time) {              \
    return getPropertiesAs<ReturnType>(tracks, name, time);                                                            \
  }                                                                                                                    \
  [[nodiscard]] static TrackValues<ReturnType> getPathProperties##Suffix(std::span<TrackW const> tracks,               \
                                                                         PropertyNames name, float time) {             \
    return getPathPropertiesAs<ReturnType>(tracks, name, time);                                                        \
  }

GENERATE_PROPERTY_GETTERS(NEVector::Vector3, Vec3)
GENERATE_PROPERTY_GETTERS(NEVector::Vector4, Vec4)
GENERATE_PROPERTY_GETTERS(NEVector::Quaternion, Quat)
GENERATE_PROPERTY_GETTERS(float, Float)

#undef GENERATE_PROPERTY_GETTERS

/**
 * @brief Folds `values[i].*member` with `op`, skipping empty ones. Nullopt if all are empty.
 *
 * Used with the batched `TrackW::GetPropertiesValuesW` / `GetPathPropertiesValuesW`, e.g.
 * `Combine(values, &PropertiesValuesW::position, std::plus())`
 */
template <std::ranges::input_range Range, typename Values, typename T, typename Op>
[[nodiscard]] constexpr std::optional<T> Combine(Range const& values, std::optional<T> Values::* member, Op op) {
  std::optional<T> result;
  //  TODO: Vectorize this with NEON
  for (auto const& value : values) {
    auto const& field = value.*member;
    if (!field) continue;
    result = result ? op(*result, *field) : *field;
  }
  return result;
}

// Macro to generate addition functions for spans
#define GENERATE_ADD_FUNCTIONS(Type, TypeName)                                                                         \
  [[nodiscard]]                                                                                                        \
  constexpr static std::optional<Type> add##TypeName##s(std::span<Type const> values) {                                \
    if (values.empty()) return std::nullopt;                                                                           \
    Type result = values[0];                                                                                           \
    for (size_t i = 1; i < values.size(); ++i) {                                                                       \
      result = result + values[i];                                                                                     \
    }                                                                                                                  \
    return result;                                                                                                     \
  }

// Macro to generate multiplication functions for spans
#define GENERATE_MUL_FUNCTIONS(Type, TypeName)                                                                         \
  [[nodiscard]]                                                                                                        \
  constexpr static std::optional<Type> multiply##TypeName##s(std::span<Type const> values) {                           \
    if (values.empty()) return std::nullopt;                                                                           \
    Type result = values[0];                                                                                           \
    for (size_t i = 1; i < values.size(); ++i) {                                                                       \
      result = result * values[i];                                                                                     \
    }                                                                                                                  \
    return result;                                                                                                     \
  }

// Generate addition functions for different types
GENERATE_ADD_FUNCTIONS(NEVector::Vector3, Vector3)
GENERATE_ADD_FUNCTIONS(NEVector::Vector4, Vector4)
GENERATE_ADD_FUNCTIONS(float, Float)

// Generate multiplication functions for different types
GENERATE_MUL_FUNCTIONS(NEVector::Vector3, Vector3)
GENERATE_MUL_FUNCTIONS(NEVector::Vector4, Vector4)
GENERATE_MUL_FUNCTIONS(NEVector::Quaternion, Quaternion)
GENERATE_MUL_FUNCTIONS(float, Float)

#pragma endregion // property_utils

} // namespace Animation
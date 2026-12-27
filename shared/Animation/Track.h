#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include "../Vector.h"
#include "../sv/small_vector.h"
#include "../Constants.h"
#include "PointDefinition.h"
#include "UnityEngine/GameObject.hpp"

#include "beatsaber-hook/shared/utils/typedefs-wrappers.hpp"

#include <chrono>

#include "../bindings.h"
#include "../binding_wrappers.hpp"

namespace Events {
struct AnimateTrackContext;
}

struct PropertyW;
struct PathPropertyW;

using PropertyNames = Tracks::ffi::PropertyNames;

struct TimeUnit {
  Tracks::ffi::CTimeUnit time{};

  constexpr TimeUnit(Tracks::ffi::CTimeUnit time) : time(time) {}
  constexpr TimeUnit() = default;
  constexpr TimeUnit(TimeUnit const&) = default;
  constexpr TimeUnit& operator=(TimeUnit const&) = default;

  [[nodiscard]] constexpr operator Tracks::ffi::CTimeUnit() const {
    return time;
  }

  // get seconds
  [[nodiscard]] constexpr uint64_t get_seconds() const {
    return time._0;
  }

  // get nanoseconds
  [[nodiscard]] constexpr uint64_t get_nanoseconds() const {
    return time._1;
  }

  constexpr bool operator<(TimeUnit o) const {
    return get_seconds() < o.get_seconds() ||
           (o.get_seconds() == get_seconds() && get_nanoseconds() < o.get_nanoseconds());
  }

  constexpr bool operator>(TimeUnit o) const {
    return o < *this;
  }

  constexpr bool operator==(TimeUnit o) const {
    return get_seconds() == o.get_seconds() && get_nanoseconds() == o.get_nanoseconds();
  }

  constexpr bool operator!=(TimeUnit o) const {
    return !(*this == o);
  }

  constexpr bool operator<=(TimeUnit o) const {
    return !(o < *this);
  }

  constexpr bool operator>=(TimeUnit o) const {
    return !(*this < o);
  }
};

/// Non-owning, non-null view of a track property. Valid while the track's holder is not mutated.
struct PropertyW {
  Tracks::ffi::ValueProperty* property;

  /// Nullopt if `property` is null.
  [[nodiscard]] static constexpr std::optional<PropertyW> From(Tracks::ffi::ValueProperty* property) {
    if (!property) return std::nullopt;
    return PropertyW(property);
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValueType GetType() const {
    return Tracks::ffi::property_get_type(property);
  }

  [[nodiscard]] Tracks::ffi::CValueProperty GetValue() const {
    return Tracks::ffi::property_get_value(property);
  }

  [[nodiscard]] TimeUnit GetTime() const {
    return Tracks::ffi::property_get_last_updated(property);
  }

  [[nodiscard]] static constexpr bool hasUpdated(Tracks::ffi::CValueProperty const& value,
                                                 TimeUnit lastCheckedTime = {}) {
    return lastCheckedTime == TimeUnit() || TimeUnit(value.last_updated) >= lastCheckedTime;
  }

  /// The value as `T` if it is set and was updated since `lastCheckedTime`.
  template <typename T>
  [[nodiscard]] static constexpr std::optional<T> Read(Tracks::ffi::CValueProperty const& value,
                                                       TimeUnit lastCheckedTime = {}) {
    if (!value.value.has_value || !hasUpdated(value, lastCheckedTime)) return std::nullopt;
    return TracksAD::As<T>(value.value.value);
  }

  template <typename T> [[nodiscard]] std::optional<T> Get(TimeUnit lastCheckedTime = {}) const {
    return Read<T>(GetValue(), lastCheckedTime);
  }

  [[nodiscard]] std::optional<NEVector::Quaternion> GetQuat(TimeUnit lastCheckedTime = {}) const {
    return Get<NEVector::Quaternion>(lastCheckedTime);
  }
  [[nodiscard]] std::optional<NEVector::Vector3> GetVec3(TimeUnit lastCheckedTime = {}) const {
    return Get<NEVector::Vector3>(lastCheckedTime);
  }
  [[nodiscard]] std::optional<NEVector::Vector4> GetVec4(TimeUnit lastCheckedTime = {}) const {
    return Get<NEVector::Vector4>(lastCheckedTime);
  }
  [[nodiscard]] std::optional<float> GetFloat(TimeUnit lastCheckedTime = {}) const {
    return Get<float>(lastCheckedTime);
  }

private:
  constexpr explicit PropertyW(Tracks::ffi::ValueProperty* property) : property(property) {}
};

/// Non-owning, non-null view of a track path property. Valid while the track's holder is not mutated.
struct PathPropertyW {
  Tracks::ffi::PathProperty* property;
  Tracks::ffi::BaseProviderContext const* context;

  /// Nullopt if `property` is null.
  [[nodiscard]] static constexpr std::optional<PathPropertyW> From(Tracks::ffi::PathProperty* property,
                                                                   Tracks::ffi::BaseProviderContext const* context) {
    if (!property) return std::nullopt;
    return PathPropertyW(property, context);
  }

  [[nodiscard]] float GetTime() const {
    return Tracks::ffi::path_property_get_time(property);
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValueType GetType() const {
    return Tracks::ffi::path_property_get_type(property);
  }

  /// Nullopt if the path has no points.
  [[nodiscard]] std::optional<Tracks::ffi::WrapBaseValue> Interpolate(float time) const {
    auto result = Tracks::ffi::path_property_interpolate(property, time, context);
    if (!result.has_value) return std::nullopt;
    return result.value;
  }

  template <typename T> [[nodiscard]] std::optional<T> InterpolateAs(float time) const {
    auto result = Interpolate(time);
    if (!result) return std::nullopt;
    return TracksAD::As<T>(*result);
  }

  /**
   * @brief Samples the path at many times (e.g. one per object) in a single FFI call.
   * @return false if the path has no points, in which case `out` is untouched.
   */
  bool InterpolateBatch(std::span<float const> times, std::span<Tracks::ffi::WrapBaseValue> out) const {
    if (times.size() != out.size()) throw std::invalid_argument("times and out differ in length");
    return Tracks::ffi::path_property_interpolate_batch(property, times.data(), out.data(), times.size(), context);
  }

  [[nodiscard]] std::optional<NEVector::Vector3> InterpolateVec3(float time) const {
    return InterpolateAs<NEVector::Vector3>(time);
  }
  [[nodiscard]] std::optional<NEVector::Vector4> InterpolateVec4(float time) const {
    return InterpolateAs<NEVector::Vector4>(time);
  }
  [[nodiscard]] std::optional<NEVector::Quaternion> InterpolateQuat(float time) const {
    return InterpolateAs<NEVector::Quaternion>(time);
  }
  [[nodiscard]] std::optional<float> InterpolateLinear(float time) const {
    return InterpolateAs<float>(time);
  }

private:
  constexpr PathPropertyW(Tracks::ffi::PathProperty* property, Tracks::ffi::BaseProviderContext const* context)
      : property(property), context(context) {}
};

struct PropertiesMapW {
  PropertiesMapW(Tracks::ffi::CPropertiesMap const& map)
      : position(PropertyW::From(map.position)), offsetPosition(PropertyW::From(map.offset_position)),
        rotation(PropertyW::From(map.rotation)), offsetRotation(PropertyW::From(map.offset_rotation)),
        scale(PropertyW::From(map.scale)), localRotation(PropertyW::From(map.local_rotation)),
        localPosition(PropertyW::From(map.local_position)), dissolve(PropertyW::From(map.dissolve)),
        dissolveArrow(PropertyW::From(map.dissolve_arrow)), time(PropertyW::From(map.time)),
        cuttable(PropertyW::From(map.cuttable)), color(PropertyW::From(map.color)),
        attentuation(PropertyW::From(map.attentuation)), fogOffset(PropertyW::From(map.fog_offset)),
        heightFogStartY(PropertyW::From(map.height_fog_start_y)),
        heightFogHeight(PropertyW::From(map.height_fog_height)) {}

  std::optional<PropertyW> position;
  std::optional<PropertyW> offsetPosition;
  std::optional<PropertyW> rotation;
  std::optional<PropertyW> offsetRotation;
  std::optional<PropertyW> scale;
  std::optional<PropertyW> localRotation;
  std::optional<PropertyW> localPosition;
  std::optional<PropertyW> dissolve;
  std::optional<PropertyW> dissolveArrow;
  std::optional<PropertyW> time;
  std::optional<PropertyW> cuttable;
  std::optional<PropertyW> color;
  std::optional<PropertyW> attentuation;
  std::optional<PropertyW> fogOffset;
  std::optional<PropertyW> heightFogStartY;
  std::optional<PropertyW> heightFogHeight;
};

struct PathPropertiesMapW {
  PathPropertiesMapW(Tracks::ffi::CPathPropertiesMap const& map, Tracks::ffi::BaseProviderContext const* context)
      : position(PathPropertyW::From(map.position, context)),
        offsetPosition(PathPropertyW::From(map.offset_position, context)),
        rotation(PathPropertyW::From(map.rotation, context)),
        offsetRotation(PathPropertyW::From(map.offset_rotation, context)),
        scale(PathPropertyW::From(map.scale, context)),
        localRotation(PathPropertyW::From(map.local_rotation, context)),
        localPosition(PathPropertyW::From(map.local_position, context)),
        definitePosition(PathPropertyW::From(map.definite_position, context)),
        dissolve(PathPropertyW::From(map.dissolve, context)),
        dissolveArrow(PathPropertyW::From(map.dissolve_arrow, context)),
        cuttable(PathPropertyW::From(map.cuttable, context)), color(PathPropertyW::From(map.color, context)) {}

  std::optional<PathPropertyW> position;
  std::optional<PathPropertyW> offsetPosition;
  std::optional<PathPropertyW> rotation;
  std::optional<PathPropertyW> offsetRotation;
  std::optional<PathPropertyW> scale;
  std::optional<PathPropertyW> localRotation;
  std::optional<PathPropertyW> localPosition;
  std::optional<PathPropertyW> definitePosition;
  std::optional<PathPropertyW> dissolve;
  std::optional<PathPropertyW> dissolveArrow;
  std::optional<PathPropertyW> cuttable;
  std::optional<PathPropertyW> color;
};

struct PropertiesValuesW {
  constexpr PropertiesValuesW() = default;
  constexpr PropertiesValuesW(Tracks::ffi::CPropertiesValues const& values)
      : position(TracksAD::details::FromOption(values.position)),
        offsetPosition(TracksAD::details::FromOption(values.offset_position)),
        rotation(TracksAD::details::FromOption(values.rotation)),
        offsetRotation(TracksAD::details::FromOption(values.offset_rotation)),
        scale(TracksAD::details::FromOption(values.scale)),
        localRotation(TracksAD::details::FromOption(values.local_rotation)),
        localPosition(TracksAD::details::FromOption(values.local_position)),
        dissolve(TracksAD::details::FromOption(values.dissolve)),
        dissolveArrow(TracksAD::details::FromOption(values.dissolve_arrow)),
        time(TracksAD::details::FromOption(values.time)), cuttable(TracksAD::details::FromOption(values.cuttable)),
        color(TracksAD::details::FromOption(values.color)),
        attentuation(TracksAD::details::FromOption(values.attentuation)),
        fogOffset(TracksAD::details::FromOption(values.fog_offset)),
        heightFogStartY(TracksAD::details::FromOption(values.height_fog_start_y)),
        heightFogHeight(TracksAD::details::FromOption(values.height_fog_height)) {}

  std::optional<NEVector::Vector3> position;
  std::optional<NEVector::Vector3> offsetPosition;
  std::optional<NEVector::Quaternion> rotation;
  std::optional<NEVector::Quaternion> offsetRotation;
  std::optional<NEVector::Vector3> scale;
  std::optional<NEVector::Quaternion> localRotation;
  std::optional<NEVector::Vector3> localPosition;
  std::optional<float> dissolve;
  std::optional<float> dissolveArrow;
  std::optional<float> time;
  std::optional<float> cuttable;
  std::optional<NEVector::Vector4> color;
  std::optional<float> attentuation;
  std::optional<float> fogOffset;
  std::optional<float> heightFogStartY;
  std::optional<float> heightFogHeight;
};

struct PathPropertiesValuesW {
  constexpr PathPropertiesValuesW() = default;
  constexpr PathPropertiesValuesW(Tracks::ffi::CPathPropertiesValues const& values)
      : position(TracksAD::details::FromOption(values.position)),
        offsetPosition(TracksAD::details::FromOption(values.offset_position)),
        rotation(TracksAD::details::FromOption(values.rotation)),
        offsetRotation(TracksAD::details::FromOption(values.offset_rotation)),
        scale(TracksAD::details::FromOption(values.scale)),
        localRotation(TracksAD::details::FromOption(values.local_rotation)),
        localPosition(TracksAD::details::FromOption(values.local_position)),
        definitePosition(TracksAD::details::FromOption(values.definite_position)),
        dissolve(TracksAD::details::FromOption(values.dissolve)),
        dissolveArrow(TracksAD::details::FromOption(values.dissolve_arrow)),
        cuttable(TracksAD::details::FromOption(values.cuttable)), color(TracksAD::details::FromOption(values.color)) {}

  std::optional<NEVector::Vector3> position;
  std::optional<NEVector::Vector3> offsetPosition;
  std::optional<NEVector::Quaternion> rotation;
  std::optional<NEVector::Quaternion> offsetRotation;
  std::optional<NEVector::Vector3> scale;
  std::optional<NEVector::Quaternion> localRotation;
  std::optional<NEVector::Vector3> localPosition;
  std::optional<NEVector::Vector3> definitePosition;
  std::optional<float> dissolve;
  std::optional<float> dissolveArrow;
  std::optional<float> cuttable;
  std::optional<NEVector::Vector4> color;
};

struct TrackW;

namespace TracksAD::details {
using GameObjectCallback = std::function<void(UnityEngine::GameObject*, bool)>;
using CWrappedCallback = decltype(Tracks::ffi::track_register_game_object_callback(nullptr, nullptr, nullptr));

/// Keeps registered callbacks alive until they are removed.
inline std::unordered_map<CWrappedCallback, std::unique_ptr<GameObjectCallback>>& GameObjectCallbacks() {
  static std::unordered_map<CWrappedCallback, std::unique_ptr<GameObjectCallback>> callbacks;
  return callbacks;
}
} // namespace TracksAD::details

/// Copyable handle to a track in a beatmap's `TracksHolderW`.
struct TrackW {
  Tracks::ffi::TrackKeyFFI track = Tracks::ffi::TrackKeyFFI{ UINT64_MAX };
  std::shared_ptr<TracksAD::TracksHolderW> internal_tracks_context;
  std::shared_ptr<TracksAD::BaseProviderContextW> base_provider_context;
  bool v2 = false;

  using CWrappedCallback = TracksAD::details::CWrappedCallback;

  TrackW() = default;
  TrackW(Tracks::ffi::TrackKeyFFI track, bool v2, std::shared_ptr<TracksAD::TracksHolderW> internal_tracks_context,
         std::shared_ptr<TracksAD::BaseProviderContextW> base_provider_context)
      : track(track), internal_tracks_context(std::move(internal_tracks_context)),
        base_provider_context(std::move(base_provider_context)), v2(v2) {}

  operator Tracks::ffi::TrackKeyFFI() const {
    return track;
  }

  explicit operator bool() const {
    return !TracksAD::details::IsNull(track) && internal_tracks_context;
  }

  bool operator==(TrackW const& rhs) const {
    return this->track._0 == rhs.track._0;
  }

  bool operator<(TrackW const& rhs) const {
    return this->track._0 < rhs.track._0;
  }

  /// Nullopt if the track is invalid. Valid until a track is added to the holder.
  [[nodiscard]] std::optional<Tracks::ffi::Track*> getTrackPtr() const {
    if (!internal_tracks_context) return std::nullopt;
    return internal_tracks_context->GetTrack(track);
  }

  [[nodiscard]] Tracks::ffi::BaseProviderContext const* getContextPtr() const {
    return base_provider_context ? base_provider_context->get() : nullptr;
  }

  [[nodiscard]] Tracks::ffi::PropertyNames AliasPropertyName(Tracks::ffi::PropertyNames original) const {
    // v2 maps aliased offsetPosition into position
    if (v2 && original == Tracks::ffi::PropertyNames::OffsetPosition) return Tracks::ffi::PropertyNames::Position;
    return original;
  }

  [[nodiscard]] std::string_view AliasPropertyName(std::string_view original) const {
    // v2 maps aliased offsetPosition into position
    if (v2 && original == TracksAD::Constants::OFFSET_POSITION) return TracksAD::Constants::POSITION;
    return original;
  }

  /// Nullopt if the track has no property `name`.
  [[nodiscard]] std::optional<PropertyW> GetProperty(std::string_view name) const {
    return PropertyW::From(Tracks::ffi::track_get_property(rawTrack(), AliasPropertyName(name).data()));
  }
  [[nodiscard]] std::optional<PropertyW> GetPropertyNamed(Tracks::ffi::PropertyNames name) const {
    return PropertyW::From(Tracks::ffi::track_get_property_by_name(rawTrack(), AliasPropertyName(name)));
  }

  /// Nullopt if the track has no path property `name`.
  [[nodiscard]] std::optional<PathPropertyW> GetPathProperty(std::string_view name) const {
    return PathPropertyW::From(Tracks::ffi::track_get_path_property(rawTrack(), AliasPropertyName(name).data()),
                               getContextPtr());
  }
  [[nodiscard]] std::optional<PathPropertyW> GetPathPropertyNamed(Tracks::ffi::PropertyNames name) const {
    return PathPropertyW::From(Tracks::ffi::track_get_path_property_by_name(rawTrack(), AliasPropertyName(name)),
                               getContextPtr());
  }

  /// Value of property `name` as `T`, if it exists, is set and was updated since `lastCheckedTime`.
  template <typename T>
  [[nodiscard]] std::optional<T> GetPropertyValue(Tracks::ffi::PropertyNames name, TimeUnit lastCheckedTime = {}) const {
    auto property = GetPropertyNamed(name);
    if (!property) return std::nullopt;
    return property->Get<T>(lastCheckedTime);
  }

  /// Path property `name` interpolated at `time` as `T`, if it exists and has points.
  template <typename T>
  [[nodiscard]] std::optional<T> InterpolatePathProperty(Tracks::ffi::PropertyNames name, float time) const {
    auto property = GetPathPropertyNamed(name);
    if (!property) return std::nullopt;
    return property->InterpolateAs<T>(time);
  }

  [[nodiscard]] Tracks::ffi::CPropertiesMap GetPropertiesMap() const {
    return Tracks::ffi::track_get_properties_map(rawTrack());
  }
  [[nodiscard]] Tracks::ffi::CPathPropertiesMap GetPathPropertiesMap() const {
    return Tracks::ffi::track_get_path_properties_map(rawTrack());
  }

  [[nodiscard]] PropertiesMapW GetPropertiesMapW() const {
    return { GetPropertiesMap() };
  }
  [[nodiscard]] PathPropertiesMapW GetPathPropertiesMapW() const {
    return { GetPathPropertiesMap(), getContextPtr() };
  }

  /// Current values of every property, in one FFI call.
  [[nodiscard]] PropertiesValuesW GetPropertiesValuesW() const {
    return Tracks::ffi::track_get_properties_values(rawTrack());
  }

  /// Every path property interpolated at `time`, in one FFI call.
  [[nodiscard]] PathPropertiesValuesW GetPathPropertiesValuesW(float time) const {
    return Tracks::ffi::track_get_path_properties_values(rawTrack(), time, getContextPtr());
  }

  /// Current property values of every track in `tracks`, in one FFI call.
  [[nodiscard]] static sbo::small_vector<PropertiesValuesW, 4> GetPropertiesValuesW(std::span<TrackW const> tracks) {
    sbo::small_vector<Tracks::ffi::Track const*, 4> ptrs;
    ptrs.reserve(tracks.size());
    for (auto const& t : tracks) {
      ptrs.push_back(t.rawTrack());
    }

    sbo::small_vector<Tracks::ffi::CPropertiesValues, 4> raw(tracks.size());
    Tracks::ffi::tracks_get_properties_values_batch(ptrs.data(), ptrs.size(), raw.data());

    return { raw.begin(), raw.end() };
  }

  /// Path properties of every track in `tracks` interpolated at `time`.
  [[nodiscard]] static sbo::small_vector<PathPropertiesValuesW, 4>
  GetPathPropertiesValuesW(std::span<TrackW const> tracks, float time) {
    sbo::small_vector<PathPropertiesValuesW, 4> values;
    values.reserve(tracks.size());
    for (auto const& t : tracks) {
      values.emplace_back(t.GetPathPropertiesValuesW(time));
    }
    return values;
  }

  void RegisterGameObject(UnityEngine::GameObject* gameObject) const {
    Tracks::ffi::track_register_game_object(rawTrack(), Tracks::ffi::GameObject{ .ptr = gameObject });
  }

  void UnregisterGameObject(UnityEngine::GameObject* gameObject) const {
    Tracks::ffi::track_unregister_game_object(rawTrack(), Tracks::ffi::GameObject{ .ptr = gameObject });
  }

  /// Invokes `callback(gameObject, added)` when a game object is added to or removed from the track.
  /// The returned handle must be passed to `RemoveGameObjectCallback`, which frees the callback.
  /// Nullopt if `callback` is empty or registration failed.
  std::optional<CWrappedCallback> RegisterGameObjectCallback(TracksAD::details::GameObjectCallback callback) const {
    if (!callback) return std::nullopt;

    auto owned = std::make_unique<TracksAD::details::GameObjectCallback>(std::move(callback));

    auto wrapper = +[](Tracks::ffi::GameObject gameObjectWrapper, bool isNew, void* userData) {
      auto const& cb = *static_cast<TracksAD::details::GameObjectCallback*>(userData);
      auto* gameObject = static_cast<UnityEngine::GameObject*>(const_cast<void*>(gameObjectWrapper.ptr));
      cb(gameObject, isNew);
    };

    auto handle = Tracks::ffi::track_register_game_object_callback(rawTrack(), wrapper, owned.get());
    if (!handle) return std::nullopt;
    TracksAD::details::GameObjectCallbacks().emplace(handle, std::move(owned));
    return handle;
  }

  void RemoveGameObjectCallback(CWrappedCallback callback) const {
    Tracks::ffi::track_remove_game_object_callback(rawTrack(), callback);
    TracksAD::details::GameObjectCallbacks().erase(callback);
  }

  void RegisterProperty(std::string_view id, PropertyW property) const {
    Tracks::ffi::track_register_property(rawTrack(), id.data(), property.property);
  }
  void RegisterPathProperty(std::string_view id, PathPropertyW property) const {
    Tracks::ffi::track_register_path_property(rawTrack(), id.data(), property.property);
  }

  /// Nullopt if the track is invalid.
  [[nodiscard]] std::optional<std::string> TryGetName() const {
    return TracksAD::details::TakeRustString(Tracks::ffi::track_get_name(rawTrack()));
  }

  [[nodiscard]] std::string GetName() const {
    return TryGetName().value_or("");
  }

  void SetName(std::string_view name) const {
    Tracks::ffi::track_set_name(rawTrack(), name.data());
  }

  /// Valid until the track's game objects change.
  [[nodiscard]] std::span<UnityEngine::GameObject* const> GetGameObjects() const {
    static_assert(sizeof(UnityEngine::GameObject*) == sizeof(Tracks::ffi::GameObject),
                  "Tracks wrapper and GameObject pointer do not match size!");
    std::size_t count = 0;
    auto const* ptr = Tracks::ffi::track_get_game_objects(rawTrack(), &count);
    if (!ptr) return {};
    return { reinterpret_cast<UnityEngine::GameObject* const*>(ptr), count };
  }

private:
  /// May be null; every `track_*` FFI function tolerates a null track.
  [[nodiscard]] Tracks::ffi::Track* rawTrack() const {
    return getTrackPtr().value_or(nullptr);
  }
};

namespace std {
template <> struct hash<TrackW> {
  size_t operator()(TrackW const& obj) const {
    return std::hash<uint64_t>()(obj.track._0);
  }
};
} // namespace std

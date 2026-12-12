#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>

#include "../Vector.h"
#include "Easings.h"
#include "../Hash.h"
#include "UnityEngine/Color.hpp"
#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/document.h"
#include "../bindings.h"
#include "../binding_wrappers.hpp"

/**
 * @brief Shared, non-null handle to an immutable point definition. Cheap to copy.
 *
 * Keeps the base provider context alive, since interpolation reads from it.
 * Absent point definitions are represented with `std::optional<PointDefinitionW>`.
 */
class PointDefinitionW {
public:
  /// Parses `value` (an array of points) as `type`. Nullopt if parsing fails; the error is logged.
  [[nodiscard]] static std::optional<PointDefinitionW>
  Parse(rapidjson::Value const& value, Tracks::ffi::WrapBaseValueType type,
        std::shared_ptr<TracksAD::BaseProviderContextW> baseProviderContext);

  [[nodiscard]] Tracks::ffi::BasePointDefinition const* get() const {
    return internalPointDefinition.get();
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValueType GetType() const {
    return Tracks::ffi::tracks_base_point_definition_get_type(get());
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValue Interpolate(float time, bool& last) const {
    return Tracks::ffi::tracks_interpolate_base_point_definition(get(), time, &last, baseProviderContext->get());
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValue Interpolate(float time) const {
    bool last;
    return Interpolate(time, last);
  }

  /// Interpolates as `T`. Default value if the point definition holds another type.
  template <typename T> [[nodiscard]] T InterpolateAs(float time, bool& last) const {
    return TracksAD::As<T>(Interpolate(time, last)).value_or(T{});
  }

  [[nodiscard]] NEVector::Vector3 InterpolateVec3(float time, bool& last) const {
    return InterpolateAs<NEVector::Vector3>(time, last);
  }
  [[nodiscard]] NEVector::Quaternion InterpolateQuaternion(float time, bool& last) const {
    return InterpolateAs<NEVector::Quaternion>(time, last);
  }
  [[nodiscard]] float InterpolateLinear(float time, bool& last) const {
    return InterpolateAs<float>(time, last);
  }
  [[nodiscard]] NEVector::Vector4 InterpolateVector4(float time, bool& last) const {
    return InterpolateAs<NEVector::Vector4>(time, last);
  }

  [[nodiscard]] NEVector::Vector3 InterpolateVec3(float time) const {
    bool last;
    return InterpolateVec3(time, last);
  }
  [[nodiscard]] NEVector::Quaternion InterpolateQuaternion(float time) const {
    bool last;
    return InterpolateQuaternion(time, last);
  }
  [[nodiscard]] float InterpolateLinear(float time) const {
    bool last;
    return InterpolateLinear(time, last);
  }
  [[nodiscard]] NEVector::Vector4 InterpolateVector4(float time) const {
    bool last;
    return InterpolateVector4(time, last);
  }

  [[nodiscard]] std::size_t count() const {
    return Tracks::ffi::tracks_base_point_definition_count(get());
  }

  [[nodiscard]] bool hasBaseProvider() const {
    return Tracks::ffi::tracks_base_point_definition_has_base_provider(get());
  }

private:
  PointDefinitionW(std::shared_ptr<Tracks::ffi::BasePointDefinition const> pointDefinition,
                   std::shared_ptr<TracksAD::BaseProviderContextW> baseProviderContext)
      : internalPointDefinition(std::move(pointDefinition)), baseProviderContext(std::move(baseProviderContext)) {}

  std::shared_ptr<Tracks::ffi::BasePointDefinition const> internalPointDefinition;
  std::shared_ptr<TracksAD::BaseProviderContextW> baseProviderContext;
};

class PointDefinitionManager {
public:
  std::unordered_map<std::string, rapidjson::Value const*, TracksAD::string_hash, TracksAD::string_equal> pointData;

  void AddPoint(std::string const& pointDataName, rapidjson::Value const& pointData);
};

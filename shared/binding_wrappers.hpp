#pragma once

#include "Vector.h"
#include "bindings.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

/**
 * RAII and type-safe wrappers over the tracks-rs C API (bindings.h).
 *
 * Conventions:
 * - Names are passed as `std::string_view` and MUST be NUL-terminated (literals, `std::string`, rapidjson strings).
 * - Anything that may be absent is returned as `std::optional`, including pointers.
 */
namespace TracksAD {

namespace details {

/// Deleter for any tracks-rs handle: calls `Free` on non-null pointers.
template <auto Free> struct FFIDeleter {
  template <typename T> void operator()(T* ptr) const noexcept {
    if (ptr) Free(ptr);
  }
};

/// Owning handle to a tracks-rs object, freed with `Free`.
template <typename T, auto Free> using FFIHandle = std::unique_ptr<T, FFIDeleter<Free>>;

/// A string allocated by tracks-rs (`CString::into_raw`), freed with `tracks_rs_free_string`.
using RustString = FFIHandle<char, &Tracks::ffi::tracks_rs_free_string>;

/// A track not yet handed to a `TracksHolder`. Destroyed if it never is.
using OwnedTrack = FFIHandle<Tracks::ffi::Track, &Tracks::ffi::track_destroy>;

/// Views a nullable C string. Nullopt if `str` is null.
[[nodiscard]] constexpr std::optional<std::string_view> ToStringView(char const* str) {
  if (!str) return std::nullopt;
  return std::string_view(str);
}

/// Takes ownership of a nullable string returned by tracks-rs and copies it. Nullopt if `str` is null.
[[nodiscard]] inline std::optional<std::string> TakeRustString(char const* str) {
  RustString owned(const_cast<char*>(str));
  if (!owned) return std::nullopt;
  return std::string(owned.get());
}

[[nodiscard]] constexpr bool IsNull(Tracks::ffi::TrackKeyFFI key) {
  return key._0 == UINT64_MAX;
}

[[nodiscard]] constexpr NEVector::Vector3 FromWrap(Tracks::ffi::WrapVec3 const& v) {
  return { v.x, v.y, v.z };
}
[[nodiscard]] constexpr NEVector::Vector4 FromWrap(Tracks::ffi::WrapVec4 const& v) {
  return { v.x, v.y, v.z, v.w };
}
[[nodiscard]] constexpr NEVector::Quaternion FromWrap(Tracks::ffi::WrapQuat const& v) {
  return { v.x, v.y, v.z, v.w };
}
[[nodiscard]] constexpr float FromWrap(float v) {
  return v;
}

/// Converts the `{ value, has_value }` option structs (Vec3Option, FloatOption...) into `std::optional`.
template <typename Option> [[nodiscard]] constexpr auto FromOption(Option const& option) {
  using T = decltype(FromWrap(option.value));
  return option.has_value ? std::optional<T>(FromWrap(option.value)) : std::nullopt;
}

/// The `WrapBaseValueType` matching a C++ value type.
template <typename T> constexpr Tracks::ffi::WrapBaseValueType WrapTypeOf() {
  if constexpr (std::is_same_v<T, float>) {
    return Tracks::ffi::WrapBaseValueType::Float;
  } else if constexpr (std::is_same_v<T, NEVector::Vector3>) {
    return Tracks::ffi::WrapBaseValueType::Vec3;
  } else if constexpr (std::is_same_v<T, NEVector::Vector4>) {
    return Tracks::ffi::WrapBaseValueType::Vec4;
  } else if constexpr (std::is_same_v<T, NEVector::Quaternion>) {
    return Tracks::ffi::WrapBaseValueType::Quat;
  } else {
    static_assert(!sizeof(T), "Unsupported tracks value type");
  }
}

} // namespace details

/// Takes (and clears) the last error recorded by tracks-rs on this thread, if any.
[[nodiscard]] inline std::optional<std::string> TakeLastError() {
  return details::TakeRustString(Tracks::ffi::tracks_rs_take_last_error());
}

/// Borrows the last error recorded by tracks-rs on this thread without clearing it.
/// Valid until the next tracks-rs call on this thread.
[[nodiscard]] inline std::optional<std::string_view> PeekLastError() {
  return details::ToStringView(Tracks::ffi::tracks_rs_last_error_message());
}

/// Version of the linked tracks-rs library.
[[nodiscard]] inline std::string_view Version() {
  return details::ToStringView(Tracks::ffi::tracks_rs_version()).value_or("unknown");
}

#pragma region value_conversion

[[nodiscard]] constexpr Tracks::ffi::WrapBaseValue MakeFloat(float value) {
  Tracks::ffi::WrapBaseValue wrap{ .ty = Tracks::ffi::WrapBaseValueType::Float };
  wrap.value.float_v = value;
  return wrap;
}

[[nodiscard]] constexpr Tracks::ffi::WrapBaseValue MakeVec3(NEVector::Vector3 const& value) {
  Tracks::ffi::WrapBaseValue wrap{ .ty = Tracks::ffi::WrapBaseValueType::Vec3 };
  wrap.value.vec3 = Tracks::ffi::WrapVec3{ value.x, value.y, value.z };
  return wrap;
}

[[nodiscard]] constexpr Tracks::ffi::WrapBaseValue MakeVec4(NEVector::Vector4 const& value) {
  Tracks::ffi::WrapBaseValue wrap{ .ty = Tracks::ffi::WrapBaseValueType::Vec4 };
  wrap.value.vec4 = Tracks::ffi::WrapVec4{ value.x, value.y, value.z, value.w };
  return wrap;
}

[[nodiscard]] constexpr Tracks::ffi::WrapBaseValue MakeQuat(NEVector::Quaternion const& value) {
  Tracks::ffi::WrapBaseValue wrap{ .ty = Tracks::ffi::WrapBaseValueType::Quat };
  wrap.value.quat = Tracks::ffi::WrapQuat{ value.x, value.y, value.z, value.w };
  return wrap;
}

/// Reads a `WrapBaseValue` as `T` (float, Vector3, Vector4 or Quaternion), or nullopt if it holds another type.
template <typename T> [[nodiscard]] constexpr std::optional<T> As(Tracks::ffi::WrapBaseValue const& value) {
  if (value.ty != details::WrapTypeOf<T>()) return std::nullopt;

  if constexpr (std::is_same_v<T, float>) {
    return value.value.float_v;
  } else if constexpr (std::is_same_v<T, NEVector::Vector3>) {
    return details::FromWrap(value.value.vec3);
  } else if constexpr (std::is_same_v<T, NEVector::Vector4>) {
    return details::FromWrap(value.value.vec4);
  } else {
    return details::FromWrap(value.value.quat);
  }
}

#pragma endregion

class TracksHolderW {
public:
  TracksHolderW() : handle(Tracks::ffi::tracks_holder_create()) {
    if (!handle) throw std::runtime_error("Failed to create TracksHolder");
  }

  [[nodiscard]] Tracks::ffi::TracksHolder* get() const {
    return handle.get();
  }

  /// Creates a track named `name` and returns its key.
  [[nodiscard]] Tracks::ffi::TrackKeyFFI AddTrack(std::string_view name) const {
    details::OwnedTrack track(Tracks::ffi::track_create_named(name.data()));
    if (!track) throw std::runtime_error("Failed to create track " + std::string(name));
    // ownership moves to the holder
    return Tracks::ffi::tracks_holder_add_track(handle.get(), track.release());
  }

  /// Nullopt if `key` is not in the holder. Valid until the holder is next mutated (a track is added).
  [[nodiscard]] std::optional<Tracks::ffi::Track*> GetTrack(Tracks::ffi::TrackKeyFFI key) const {
    auto* track = Tracks::ffi::tracks_holder_get_track_mut(handle.get(), key);
    if (!track) return std::nullopt;
    return track;
  }

  [[nodiscard]] std::optional<Tracks::ffi::TrackKeyFFI> GetTrackKey(std::string_view name) const {
    auto key = Tracks::ffi::tracks_holder_get_track_key(handle.get(), name.data());
    if (details::IsNull(key)) return std::nullopt;
    return key;
  }

  [[nodiscard]] std::size_t Count() const {
    return Tracks::ffi::tracks_holder_count(handle.get());
  }

private:
  details::FFIHandle<Tracks::ffi::TracksHolder, &Tracks::ffi::tracks_holder_destroy> handle;
};

class BaseProviderContextW {
public:
  BaseProviderContextW() : handle(Tracks::ffi::base_provider_context_create()) {
    if (!handle) throw std::runtime_error("Failed to create BaseProviderContext");
  }

  [[nodiscard]] Tracks::ffi::BaseProviderContext* get() const {
    return handle.get();
  }

  void Update(float deltaTime) const {
    Tracks::ffi::base_provider_context_update(handle.get(), deltaTime);
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValueType GetType(std::string_view key) const {
    return Tracks::ffi::base_provider_context_get_type(handle.get(), key.data());
  }

  [[nodiscard]] Tracks::ffi::WrapBaseValue GetBaseValue(std::string_view key) const {
    return Tracks::ffi::base_provider_context_get_value(handle.get(), key.data());
  }

  void SetBaseValue(std::string_view key, Tracks::ffi::WrapBaseValue const& value) const {
    Tracks::ffi::base_provider_context_set_value(handle.get(), key.data(), value);
  }

  /// Sets `names[i]` to `values[i]` in a single FFI call.
  void SetBaseValues(std::span<std::string_view const> names,
                     std::span<Tracks::ffi::WrapBaseValue const> values) const {
    if (names.size() != values.size()) throw std::invalid_argument("names and values differ in length");

    constexpr std::size_t stackCapacity = 64;
    std::array<char const*, stackCapacity> stackPtrs;
    std::vector<char const*> heapPtrs;
    std::span<char const*> ptrs(stackPtrs.data(), names.size());
    if (names.size() > stackCapacity) {
      heapPtrs.resize(names.size());
      ptrs = heapPtrs;
    }
    std::ranges::transform(names, ptrs.begin(), [](std::string_view name) { return name.data(); });

    Tracks::ffi::base_provider_context_set_values(handle.get(), ptrs.data(), values.data(), names.size());
  }

  /// The value as `T`, or nullopt if missing or of another type.
  template <typename T> [[nodiscard]] std::optional<T> TryGet(std::string_view key) const {
    return As<T>(GetBaseValue(key));
  }

  /// The value as `T`. Throws if missing or of another type.
  template <typename T> [[nodiscard]] T Get(std::string_view key) const {
    auto value = TryGet<T>(key);
    if (!value) throw std::runtime_error("Base value is missing or has the wrong type: " + std::string(key));
    return *value;
  }

  [[nodiscard]] float GetFloatValue(std::string_view key) const {
    return Get<float>(key);
  }
  [[nodiscard]] NEVector::Vector3 GetVector3Value(std::string_view key) const {
    return Get<NEVector::Vector3>(key);
  }
  [[nodiscard]] NEVector::Quaternion GetQuatValue(std::string_view key) const {
    return Get<NEVector::Quaternion>(key);
  }
  [[nodiscard]] NEVector::Vector4 GetVector4Value(std::string_view key) const {
    return Get<NEVector::Vector4>(key);
  }

  void SetFloatValue(std::string_view key, float value) const {
    SetBaseValue(key, MakeFloat(value));
  }
  void SetVector3Value(std::string_view key, NEVector::Vector3 const& value) const {
    SetBaseValue(key, MakeVec3(value));
  }
  void SetQuatValue(std::string_view key, NEVector::Quaternion const& value) const {
    SetBaseValue(key, MakeQuat(value));
  }
  void SetVector4Value(std::string_view key, NEVector::Vector4 const& value) const {
    SetBaseValue(key, MakeVec4(value));
  }

private:
  details::FFIHandle<Tracks::ffi::BaseProviderContext, &Tracks::ffi::base_provider_context_destroy> handle;
};

/// Owned, immutable event data built from a `CEventData`.
class EventDataW {
public:
  /// Converts `data` into Rust event data. Throws with the Rust error message on failure.
  explicit EventDataW(Tracks::ffi::CEventData const& data) : handle(Tracks::ffi::event_data_to_rust(&data)) {
    if (!handle) {
      throw std::runtime_error("Failed to convert event data: " + TakeLastError().value_or("unknown error"));
    }
  }

  [[nodiscard]] Tracks::ffi::EventData const* get() const {
    return handle.get();
  }

private:
  details::FFIHandle<Tracks::ffi::EventData, &Tracks::ffi::event_data_dispose> handle;
};

class CoroutineManagerW {
public:
  CoroutineManagerW() : handle(Tracks::ffi::create_coroutine_manager()) {
    if (!handle) throw std::runtime_error("Failed to create CoroutineManager");
  }

  [[nodiscard]] Tracks::ffi::CoroutineManager* get() const {
    return handle.get();
  }

  void StartCoroutine(float bpm, float songTime, BaseProviderContextW const& context, TracksHolderW const& tracksHolder,
                      EventDataW const& eventData) const {
    Tracks::ffi::start_event_coroutine(handle.get(), bpm, songTime, context.get(), tracksHolder.get(),
                                       eventData.get());
  }

  void PollCoroutines(float songTime, BaseProviderContextW const& context, TracksHolderW const& tracksHolder) const {
    Tracks::ffi::poll_events(handle.get(), songTime, context.get(), tracksHolder.get());
  }

private:
  details::FFIHandle<Tracks::ffi::CoroutineManager, &Tracks::ffi::destroy_coroutine_manager> handle;
};
} // namespace TracksAD

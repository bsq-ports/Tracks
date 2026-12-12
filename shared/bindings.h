#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#ifdef __cplusplus
namespace Tracks {
namespace ffi {
#endif  // __cplusplus

enum WrapBaseValueType
#if defined(__cplusplus) || __STDC_VERSION__ >= 202311L
  : uint8_t
#endif // defined(__cplusplus) || __STDC_VERSION__ >= 202311L
 {
  Float = 3,
  Vec3 = 0,
  Vec4 = 2,
  Quat = 1,
  Unknown = UINT8_MAX,
};
#ifndef __cplusplus
#if __STDC_VERSION__ >= 202311L
typedef enum WrapBaseValueType WrapBaseValueType;
#else
typedef uint8_t WrapBaseValueType;
#endif // __STDC_VERSION__ >= 202311L
#endif // __cplusplus

typedef enum Functions {
  EaseLinear,
  EaseStep,
  EaseInQuad,
  EaseOutQuad,
  EaseInOutQuad,
  EaseInCubic,
  EaseOutCubic,
  EaseInOutCubic,
  EaseInQuart,
  EaseOutQuart,
  EaseInOutQuart,
  EaseInQuint,
  EaseOutQuint,
  EaseInOutQuint,
  EaseInSine,
  EaseOutSine,
  EaseInOutSine,
  EaseInCirc,
  EaseOutCirc,
  EaseInOutCirc,
  EaseInExpo,
  EaseOutExpo,
  EaseInOutExpo,
  EaseInElastic,
  EaseOutElastic,
  EaseInOutElastic,
  EaseInBack,
  EaseOutBack,
  EaseInOutBack,
  EaseInBounce,
  EaseOutBounce,
  EaseInOutBounce,
} Functions;

enum CEventTypeEnum
#if defined(__cplusplus) || __STDC_VERSION__ >= 202311L
  : uint32_t
#endif // defined(__cplusplus) || __STDC_VERSION__ >= 202311L
 {
  AnimateTrack = 0,
  AssignPathAnimation = 1,
};
#ifndef __cplusplus
#if __STDC_VERSION__ >= 202311L
typedef enum CEventTypeEnum CEventTypeEnum;
#else
typedef uint32_t CEventTypeEnum;
#endif // __STDC_VERSION__ >= 202311L
#endif // __cplusplus

/**
 * An enumeration of common property names used in Tracks.
 */
enum PropertyNames
#if defined(__cplusplus) || __STDC_VERSION__ >= 202311L
  : uint32_t
#endif // defined(__cplusplus) || __STDC_VERSION__ >= 202311L
 {
  Position,
  OffsetPosition,
  Rotation,
  OffsetRotation,
  Scale,
  LocalRotation,
  LocalPosition,
  DefinitePosition,
  Dissolve,
  DissolveArrow,
  Time,
  Cuttable,
  Color,
  Attentuation,
  FogOffset,
  HeightFogStartY,
  HeightFogHeight,
  UnknownPropertyName,
};
#ifndef __cplusplus
#if __STDC_VERSION__ >= 202311L
typedef enum PropertyNames PropertyNames;
#else
typedef uint32_t PropertyNames;
#endif // __STDC_VERSION__ >= 202311L
#endif // __cplusplus

typedef enum CEventPropertyIdType {
  CString = 0,
  PropertyName = 1,
} CEventPropertyIdType;

typedef struct BaseFFIProviderValues BaseFFIProviderValues;

/**
 * Point definitions are used to describe what happens over the course of an animation,
 * they are used slightly differently for different properties.
 * They consist of a collection of points over time.
 *
 * Cloning is cheap because the underlying data is reference counted, so you can clone a point definition to use it in multiple places without copying the underlying data.
 */
typedef struct BasePointDefinition BasePointDefinition;

/**
 * Context for base value providers
 * Holds all the base values that can be accessed
 * by base value providers
 *
 * This context is passed to the value providers
 * to get the current base values
 */
typedef struct BaseProviderContext BaseProviderContext;

typedef struct BasicPointDefinition_Vec4 BasicPointDefinition_Vec4;

typedef struct BasicPointDefinition_f32 BasicPointDefinition_f32;

/**
 * Drives time-based track events (`AnimateTrack` and `AssignPathAnimation`).
 *
 * # Coroutines
 * A coroutine is a `CoroutineTask`: the state of one event that is still running.
 * It holds the target track and property, the start time, the duration (beats converted to
 * song time using the BPM), the easing, the repeat count and the point definition. Each poll
 * runs one step, which returns [`ControlFlow::Continue`] (keep running) or
 * [`ControlFlow::Break`] (finished; remove it). This mirrors the Unity coroutines
 * used by the original C# implementation, but here the caller drives them with song time.
 *
 * # Starting and overriding events
 * [`Self::start_event_coroutine`] first cancels any running coroutine with the same track
 * *and* event type. Each `(track, property)` pair has at most one active coroutine, so a
 * new event takes over a property that is still animating. Events on other tracks, or on
 * other properties of the same track, are unaffected.
 *
 * The new event is not queued if:
 * - it has no point data, so the target property is cleared (`set_null`),
 * - it has zero duration or has already fully elapsed (repeats included), so the final value is applied,
 * - it is a single static point with no base provider, so that value is applied once.
 *
 * Otherwise its first frame runs straight away, through the same step as every later poll,
 * and it is queued unless that step already finished it.
 *
 * # Animating properties (`AnimateTrack`)
 * Each poll computes `elapsed / duration`, clamps it to `[0, 1]`, applies the easing,
 * interpolates the point definition, and writes the result to the track's `ValueProperty`.
 * When an iteration ends and `repeat > 0`, the start time moves forward by one duration and
 * the animation runs again. A large time step can finish several iterations in one poll.
 * Point definitions with base providers are never finished early, because their output
 * can still change after the last point is reached.
 *
 * # Animating path properties (`AssignPathAnimation`)
 * When the event starts, the track's `PathProperty` keeps its current path as the previous
 * path and takes the event's point definition as the new path. Objects sample the path at
 * their own lifetime. The coroutine only advances the eased `interpolate_time`, which
 * controls the blend from the previous path to the new path. When the duration ends, the
 * path property is finished: the previous path is dropped and only the new path is used.
 *
 * Call [`Self::poll_events`] once per frame with the current song time.
 */
typedef struct CoroutineManager CoroutineManager;

typedef struct EventData EventData;

/**
 * A PathPropertiesMap holds a collection of PathProperties associated with a Track.
 * Fast access to common path properties is provided via dedicated fields.
 */
typedef struct PathPropertiesMap PathPropertiesMap;

/**
 * A structure to manage interpolation between two point definitions over time.
 */
typedef struct PointDefinitionInterpolation PointDefinitionInterpolation;

typedef struct QuaternionPointDefinition QuaternionPointDefinition;

/**
 * Evaluates track events at any song time, instead of stepping forward like [`super::coroutine_manager::CoroutineManager`].
 *
 * All events are registered up front. They are grouped into one timeline per
 * `(track, property)` and sorted by start time. Starting an event overrides the previous
 * one on the same property, so the state at song time `x` depends only on the **last event
 * with `start <= x`**. A path property also needs the event before it, because that is the
 * path it blends from. Nothing has to be replayed, so you can seek forwards or backwards.
 *
 * - [`Self::value_at`] and [`Self::path_at`] are read-only queries.
 * - [`Self::apply`] writes the snapshot at `x` into a [`TracksHolder`]. Properties with no
 *   active event at `x` are reset to `None`.
 *
 * The evaluation rules match `CoroutineManager`:
 * - `AnimateTrack` repeats `repeat + 1` times and then holds the final value.
 * - `AssignPathAnimation` blends from the previous path to the new one over the duration, then finishes.
 * - Events with no point data clear the property.
 *
 * # Adding and removing events
 * Events can be added and removed at any time, in any order. [`Self::add_event`] returns an
 * [`EventId`] that [`Self::remove_event`] takes back. [`Self::remove_events_between`] removes every
 * event of a track, on any property, that starts in a time range, and [`Self::clear`] removes everything.
 * Removing an event makes the previous one on that property active again, once [`Self::apply`]
 * runs again. A property whose events were all removed individually is reset to `None` by that
 * `apply`, but [`Self::clear`] forgets the properties, so `apply` no longer touches them.
 */
typedef struct TimelineCoroutineManager TimelineCoroutineManager;

/**
 * A Track represents a collection of properties and path properties associated with game objects.
 * It allows registering, retrieving, and managing properties and game objects.
 */
typedef struct Track Track;

typedef struct TracksHolder TracksHolder;

typedef struct ValueProperty ValueProperty;

typedef struct Vector3PointDefinition Vector3PointDefinition;

typedef struct WrappedValues {
  const float *values;
  uintptr_t length;
} WrappedValues;

typedef struct WrappedValues (*BaseFFIProvider)(const struct BaseProviderContext*, void*);

typedef struct WrapVec3 {
  float x;
  float y;
  float z;
} WrapVec3;

typedef struct WrapQuat {
  float x;
  float y;
  float z;
  float w;
} WrapQuat;

typedef struct WrapVec4 {
  float x;
  float y;
  float z;
  float w;
} WrapVec4;

typedef union WrapBaseValueUnion {
  struct WrapVec3 vec3;
  struct WrapQuat quat;
  struct WrapVec4 vec4;
  float float_v;
} WrapBaseValueUnion;

typedef struct WrapBaseValue {
  WrapBaseValueType ty;
  union WrapBaseValueUnion value;
} WrapBaseValue;

typedef union CEventPropertyId {
  const char *property_str;
  PropertyNames property_name;
} CEventPropertyId;

typedef struct CEventType {
  CEventTypeEnum ty;
  union CEventPropertyId property_id;
  enum CEventPropertyIdType property_id_type;
} CEventType;

typedef struct TrackKeyFFI {
  uint64_t _0;
} TrackKeyFFI;

typedef struct CEventData {
  /**
   * duration in beats
   */
  float raw_duration;
  enum Functions easing;
  uint32_t repeat;
  /**
   * start time on the song clock, in seconds
   */
  float start_time;
  struct CEventType event_type;
  struct TrackKeyFFI track_key;
  /**
   * nullable pointer to BasePointDefinition
   */
  const struct BasePointDefinition *point_data_ptr;
} CEventData;

/**
 * Events parsed by `event_data_from_json`.
 *
 * Each event is owned separately: free it with `event_data_dispose`.
 * Free the array itself with `event_data_list_free`.
 */
typedef struct CEventDataList {
  /**
   * `len` owned event pointers, each usable with `timeline_add_event`.
   */
  struct EventData *const *events;
  uintptr_t len;
} CEventDataList;

typedef struct BasicPointDefinition_f32 FloatPointDefinition;

typedef struct FloatInterpolationResult {
  float value;
  bool is_last;
} FloatInterpolationResult;

typedef struct QuaternionInterpolationResult {
  struct WrapQuat value;
  bool is_last;
} QuaternionInterpolationResult;

typedef struct Vector3InterpolationResult {
  struct WrapVec3 value;
  bool is_last;
} Vector3InterpolationResult;

typedef struct BasicPointDefinition_Vec4 Vector4PointDefinition;

typedef struct Vector4InterpolationResult {
  struct WrapVec4 value;
  bool is_last;
} Vector4InterpolationResult;

typedef struct PointDefinitionInterpolation PathProperty;

typedef struct CValueNullable {
  bool has_value;
  struct WrapBaseValue value;
} CValueNullable;

typedef struct CTimeUnit {
  uint64_t _0;
  uint32_t _1;
} CTimeUnit;

typedef struct CValueProperty {
  struct CValueNullable value;
  struct CTimeUnit last_updated;
} CValueProperty;

/**
 * Identifies an event added with `timeline_add_event`.
 */
typedef struct CEventId {
  struct TrackKeyFFI track_key;
  uint64_t id;
} CEventId;

/**
 * The blend state of a path property at a song time. See `timeline_path_blend`.
 */
typedef struct CPathBlend {
  /**
   * Whether any event ever targets this path property. The other fields are only meaningful if true.
   */
  bool exists;
  /**
   * Whether a previous path is still being blended from.
   */
  bool has_prev_point;
  /**
   * Whether there is an active path. False before the first event or after a null event.
   */
  bool has_point;
  /**
   * Eased blend from the previous path to the active one.
   */
  float interpolate_time;
} CPathBlend;

typedef struct GameObject {
  const void *ptr;
} GameObject;

typedef struct CPropertiesMap {
  struct ValueProperty *position;
  struct ValueProperty *offset_position;
  struct ValueProperty *rotation;
  struct ValueProperty *offset_rotation;
  struct ValueProperty *scale;
  struct ValueProperty *local_rotation;
  struct ValueProperty *local_position;
  struct ValueProperty *dissolve;
  struct ValueProperty *dissolve_arrow;
  struct ValueProperty *time;
  struct ValueProperty *cuttable;
  struct ValueProperty *color;
  struct ValueProperty *attentuation;
  struct ValueProperty *fog_offset;
  struct ValueProperty *height_fog_start_y;
  struct ValueProperty *height_fog_height;
} CPropertiesMap;

typedef struct CPathPropertiesMap {
  PathProperty *position;
  PathProperty *offset_position;
  PathProperty *rotation;
  PathProperty *offset_rotation;
  PathProperty *scale;
  PathProperty *local_rotation;
  PathProperty *local_position;
  PathProperty *definite_position;
  PathProperty *dissolve;
  PathProperty *dissolve_arrow;
  PathProperty *cuttable;
  PathProperty *color;
} CPathPropertiesMap;

typedef struct Vec3Option {
  struct WrapVec3 value;
  bool has_value;
} Vec3Option;

typedef struct QuatOption {
  struct WrapQuat value;
  bool has_value;
} QuatOption;

typedef struct FloatOption {
  float value;
  bool has_value;
} FloatOption;

typedef struct Vec4Option {
  struct WrapVec4 value;
  bool has_value;
} Vec4Option;

typedef struct CPropertiesValues {
  struct Vec3Option position;
  struct Vec3Option offset_position;
  struct QuatOption rotation;
  struct QuatOption offset_rotation;
  struct Vec3Option scale;
  struct QuatOption local_rotation;
  struct Vec3Option local_position;
  struct FloatOption dissolve;
  struct FloatOption dissolve_arrow;
  struct FloatOption time;
  struct FloatOption cuttable;
  struct Vec4Option color;
  struct FloatOption attentuation;
  struct FloatOption fog_offset;
  struct FloatOption height_fog_start_y;
  struct FloatOption height_fog_height;
} CPropertiesValues;

typedef struct CPathPropertiesValues {
  struct Vec3Option position;
  struct Vec3Option offset_position;
  struct QuatOption rotation;
  struct QuatOption offset_rotation;
  struct Vec3Option scale;
  struct QuatOption local_rotation;
  struct Vec3Option local_position;
  struct Vec3Option definite_position;
  struct FloatOption dissolve;
  struct FloatOption dissolve_arrow;
  struct FloatOption cuttable;
  struct Vec4Option color;
} CPathPropertiesValues;

typedef void (*CGameObjectCallback)(struct GameObject, bool, void*);



#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * Create a new `BaseProviderContext` and return a raw pointer to it.
 */
struct BaseProviderContext *base_provider_context_create(void);

/**
 * Destroy a `BaseProviderContext` previously returned by `base_provider_context_create`.
 *
 * # Safety
 * - `ctx` must be null or a pointer returned by `base_provider_context_create` that has not been destroyed yet.
 * - `ctx` must not be used after this call.
 */
void base_provider_context_destroy(struct BaseProviderContext *ctx);

/**
 * Create a `BaseFFIProviderValues` wrapper from a C function pointer and user value.
 *
 * # Safety
 * - `func` must be a valid pointer to a `BaseFFIProvider` function table and not null.
 * - `user_value` is passed through as-is and its ownership remains with the caller.
 */
struct BaseFFIProviderValues *tracks_make_base_ffi_provider(const BaseFFIProvider *func,
                                                            void *user_value);

/**
 * Set a base provider value by name. `value` is a `WrapBaseValue` (C layout) converted into `BaseValue`.
 *
 * # Safety
 * - `ctx` must be null or a valid pointer to a `BaseProviderContext`.
 * - `base` must be null or a valid, null-terminated C string.
 */
void base_provider_context_set_value(struct BaseProviderContext *ctx,
                                     const char *base,
                                     struct WrapBaseValue value);

/**
 * Set `len` base provider values in one call: `names[i]` is set to `values[i]`.
 * Entries with a null or non-UTF-8 name, or a value of type `Unknown` (unset), are skipped.
 *
 * Does nothing if `ctx`, `names` or `values` is null.
 *
 * # Safety
 * - `ctx` must be null or a valid pointer to a `BaseProviderContext`.
 * - `names` must point to `len` entries, each null or a valid, NUL-terminated C string.
 * - `values` must point to `len` readable `WrapBaseValue`s.
 */
void base_provider_context_set_values(struct BaseProviderContext *ctx,
                                      const char *const *names,
                                      const struct WrapBaseValue *values,
                                      uintptr_t len);

/**
 * Get a base provider value by name as a `WrapBaseValue`.
 * The returned `WrapBaseValue` points into data owned by `ctx` (via slice pointer), callers must not free it.
 *
 * # Safety
 * - `ctx` must be null or a valid pointer to a `BaseProviderContext`.
 * - `base` must be null or a valid, null-terminated C string.
 */
struct WrapBaseValue base_provider_context_get_value(const struct BaseProviderContext *ctx,
                                                     const char *base);

/**
 * Get base provider values as a pointer+length pair. The returned `WrappedValues` borrows data from `ctx`.
 *
 * # Safety
 * - `ctx` must be null or a valid pointer to a `BaseProviderContext`.
 * - `base` must be null or a valid, null-terminated C string.
 * - The returned pointer is only valid until `ctx` is next mutated or destroyed.
 */
struct WrappedValues base_provider_context_get_values_array(const struct BaseProviderContext *ctx,
                                                            const char *base);

/**
 * Get the type of the base provider value for `base` (Vec3/Quat/Vec4/Float)
 *
 * # Safety
 * - `ctx` must be null or a valid pointer to a `BaseProviderContext`.
 * - `base` must be null or a valid, null-terminated C string.
 */
WrapBaseValueType base_provider_context_get_type(const struct BaseProviderContext *ctx,
                                                 const char *base);

/**
 * Call `update_providers` on the `BaseProviderContext` with a delta time.
 *
 * # Safety
 * - `ctx` must be null or a valid pointer to a `BaseProviderContext`.
 * - No other reference to `ctx` may be in use during the call.
 */
void base_provider_context_update(struct BaseProviderContext *ctx, float delta);

/**
 * Creates a new CoroutineManager instance and returns a raw pointer to it.
 * The caller is responsible for freeing the memory using destroy_coroutine_manager.
 */
struct CoroutineManager *create_coroutine_manager(void);

/**
 * Destroys a `CoroutineManager` instance, freeing its memory.
 *
 * # Safety
 * - `manager` must be a pointer previously returned by `create_coroutine_manager` and not already freed.
 * - Passing a null pointer is a no-op.
 */
void destroy_coroutine_manager(struct CoroutineManager *manager);

/**
 * Starts an event coroutine in the manager. Consumes `event_data`.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `CoroutineManager`.
 * - `context` must be a valid pointer to a `BaseProviderContext` for the duration of the call.
 * - `tracks_holder` must be a valid pointer to a `TracksHolder`.
 * - `event_data` must be a pointer returned by `event_data_to_rust`. The data is cloned, so the caller retains ownership.
 */
void start_event_coroutine(struct CoroutineManager *manager,
                           float bpm,
                           float song_time,
                           const struct BaseProviderContext *context,
                           struct TracksHolder *tracks_holder,
                           const struct EventData *event_data);

/**
 * Polls all events in the manager, updating their state based on the current song time.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `CoroutineManager`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `tracks_holder` must be a valid pointer to a `TracksHolder`.
 */
void poll_events(struct CoroutineManager *manager,
                 float song_time,
                 const struct BaseProviderContext *context,
                 struct TracksHolder *tracks_holder);

/**
 * C-compatible wrapper for easing functions
 */
float interpolate_easing(enum Functions easing_function, float t);

/**
 * Gets an easing function by index (useful for FFI where enums might be troublesome)
 * Returns Functions::EaseLinear if the index is out of bounds
 */
enum Functions get_easing_function_by_index(int32_t index);

/**
 * Gets the total number of available easing functions
 */
int32_t get_easing_function_count(void);

/**
 * Converts a `CEventData` into a Rust `EventData`.
 * Does not consume the input struct; returns an owned pointer to a newly allocated `EventData`.
 *
 * # Safety
 * - `c_event_data` must be a valid, non-null pointer to a `CEventData`.
 * - Any C strings referenced inside `c_event_data` must be valid null-terminated pointers.
 * - The returned pointer is owned by the caller and must be freed by calling `event_data_dispose`.
 */
struct EventData *event_data_to_rust(const struct CEventData *c_event_data);

/**
 * Dispose of an `EventData` previously returned by `event_data_to_rust`.
 *
 * # Safety
 * - `event_data` must be a pointer previously returned by `event_data_to_rust` and not already freed.
 * - Passing a null pointer is a no-op.
 */
void event_data_dispose(struct EventData *event_data);

/**
 * Parse one V3 Heck event (`{"b": .., "t": "AnimateTrack" | "AssignPathAnimation", "d": {..}}`)
 * from a NUL-terminated UTF-8 JSON document, without building `CEventData` on the caller side.
 *
 * The event may target several tracks and animate several properties, so one `EventData`
 * is produced per (track, property) pair. Every referenced track must already be in `holder`,
 * and every animated property must be registered on it (built-in properties always are).
 *
 * `named_point_defs_json` is the beatmap's `pointDefinitions` object
 * (`{ "name": [[...], ...] }`); it resolves properties written as a name. May be null.
 *
 * On error returns an empty list (`events == NULL`, `len == 0`) and sets the last error
 * (see `tracks_rs_take_last_error`).
 *
 * # Safety
 * - `event_json` must be a valid NUL-terminated C string.
 * - `named_point_defs_json` must be null or a valid NUL-terminated C string.
 * - `holder` and `context` must be valid pointers.
 */
struct CEventDataList event_data_from_json(const char *event_json,
                                           float bpm,
                                           struct TracksHolder *holder,
                                           struct BaseProviderContext *context,
                                           const char *named_point_defs_json);

/**
 * Free the array of a list returned by `event_data_from_json`.
 * The events in it are not freed: dispose each with `event_data_dispose`.
 *
 * # Safety
 * - `list` must have been returned by `event_data_from_json` and not already freed.
 */
void event_data_list_free(struct CEventDataList list);

/**
 * Address of a counter that increases every time any thread records an error.
 *
 * Read it once and keep the pointer: it is valid for the life of the library.
 * A thread that remembers the value it last saw only needs
 * [`tracks_rs_take_last_error`] when the counter has changed. The counter is
 * shared by all threads, so a change may come from another thread, in which
 * case `tracks_rs_take_last_error` returns null.
 *
 * # Safety
 * - This function is FFI-safe and does not unwind. Read the counter atomically
 *   (for example with a volatile 32-bit load).
 */
const uint32_t *tracks_rs_error_generation(void);

/**
 * Take the last error message for the current thread.
 *
 * Returns a newly allocated, NUL-terminated string owned by the caller, or a
 * null pointer when no error is pending. Free the result with
 * [`tracks_rs_free_string`].
 *
 * # Safety
 * - This function is FFI-safe and does not unwind.
 */
char *tracks_rs_take_last_error(void);

/**
 * Borrow the last error message for the current thread without clearing it.
 *
 * The returned pointer is owned by the library and remains valid until the
 * error slot is mutated or the thread exits. Prefer
 * [`tracks_rs_take_last_error`] when the caller needs to keep the string.
 *
 * # Safety
 * - This function is FFI-safe and does not unwind.
 */
const char *tracks_rs_last_error_message(void);

/**
 * Clear the last error message for the current thread.
 *
 * # Safety
 * - This function is FFI-safe and does not unwind.
 */
void tracks_rs_clear_last_error(void);

/**
 * Free a string previously returned by [`tracks_rs_take_last_error`].
 *
 * # Safety
 * - `value` must be null or a pointer returned by [`tracks_rs_take_last_error`]
 *   that has not already been freed.
 */
void tracks_rs_free_string(char *value);

/**
 * Version of the native library, as a static NUL-terminated string.
 *
 * # Safety
 * - The returned pointer is static and must not be freed.
 */
const char *tracks_rs_version(void);

/**
 * Parse a base point definition from a NUL-terminated UTF-8 JSON document.
 *
 * # Safety
 * - `json` must be a valid, NUL-terminated UTF-8 C string.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct BasePointDefinition *tracks_make_base_point_definition_from_json(const char *json,
                                                                        WrapBaseValueType ty,
                                                                        struct BaseProviderContext *context);

/**
 * BASE POINT DEFINITION FREE
 *
 * # Safety
 * - `point_definition` must be a pointer previously returned by `tracks_make_base_point_definition_from_json`.
 * - After calling this function the pointer is invalid and must not be used again.
 * - Passing a null pointer is allowed and is a no-op.
 */
void base_point_definition_free(struct BasePointDefinition *point_definition);

/**
 * Interpolate a base point definition at a given time.
 *
 * # Safety
 * - `point_definition` must be a valid, non-null pointer to a `BasePointDefinition`.
 * - `is_last_out` must be a valid, non-null pointer to a `bool` to receive the `is_last` flag.
 * - `context` must be a valid pointer to `BaseProviderContext` for the duration of the call.
 * - This function does not take ownership of any pointers passed in.
 * - Do not rely on the returned `WrapBaseValue` containing any borrowed references; it is an owned value.
 */
struct WrapBaseValue tracks_interpolate_base_point_definition(const struct BasePointDefinition *point_definition,
                                                              float time,
                                                              bool *is_last_out,
                                                              struct BaseProviderContext *context);

/**
 * Return number of points in the point definition.
 *
 * # Safety
 * - `point_definition` must be a valid, non-null pointer to a `BasePointDefinition`.
 */
uintptr_t tracks_base_point_definition_count(const struct BasePointDefinition *point_definition);

/**
 * Check whether the point definition references a base provider.
 *
 * # Safety
 * - `point_definition` must be a valid, non-null pointer to a `BasePointDefinition`.
 */
bool tracks_base_point_definition_has_base_provider(const struct BasePointDefinition *point_definition);

/**
 * Get the `WrapBaseValueType` of the point definition.
 * # Safety
 * - `point_definition` must be a valid, non-null pointer to a `BasePointDefinition`.
 */
WrapBaseValueType tracks_base_point_definition_get_type(const struct BasePointDefinition *point_definition);

/**
 * Parse a float point definition from a NUL-terminated UTF-8 JSON document.
 *
 * # Safety
 * - `json` must be a valid, NUL-terminated UTF-8 C string.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
const FloatPointDefinition *tracks_make_float_point_definition_from_json(const char *json,
                                                                         struct BaseProviderContext *context);

/**
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `FloatPointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct FloatInterpolationResult tracks_interpolate_float(const FloatPointDefinition *point_definition,
                                                         float time,
                                                         struct BaseProviderContext *context);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `FloatPointDefinition`.
 */
uintptr_t tracks_float_count(const FloatPointDefinition *point_definition);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `FloatPointDefinition`.
 */
bool tracks_float_has_base_provider(const FloatPointDefinition *point_definition);

/**
 * Interpolates a float point definition at each of `len` times, writing the values to `out`.
 * Per-element `is_last` flags are not reported. Null pointers or `len == 0` are a no-op.
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `FloatPointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `f32`s.
 */
void tracks_interpolate_float_batch(const FloatPointDefinition *point_definition,
                                    const float *times,
                                    float *out,
                                    uintptr_t len,
                                    const struct BaseProviderContext *context);

/**
 * Frees a point definition returned by the matching constructor.
 *
 * # Safety
 * - `point_definition` must be null or a pointer returned by the matching
 *   `tracks_make_*_point_definition` function and not already freed.
 */
void tracks_free_float_point_definition(FloatPointDefinition *point_definition);

/**
 * Parse a quaternion point definition from a NUL-terminated UTF-8 JSON document.
 *
 * # Safety
 * - `json` must be a valid, NUL-terminated UTF-8 C string.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
const struct QuaternionPointDefinition *tracks_make_quat_point_definition_from_json(const char *json,
                                                                                    struct BaseProviderContext *context);

/**
 * Interpolate a Quaternion point definition at `time`.
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `QuaternionPointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct QuaternionInterpolationResult tracks_interpolate_quat(const struct QuaternionPointDefinition *point_definition,
                                                             float time,
                                                             struct BaseProviderContext *context);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `QuaternionPointDefinition`.
 */
uintptr_t tracks_quat_count(const struct QuaternionPointDefinition *point_definition);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `QuaternionPointDefinition`.
 */
bool tracks_quat_has_base_provider(const struct QuaternionPointDefinition *point_definition);

/**
 * Interpolates a Quaternion point definition at each of `len` times, writing the values to `out`.
 * Per-element `is_last` flags are not reported. Null pointers or `len == 0` are a no-op.
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `QuaternionPointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `WrapQuat`s.
 */
void tracks_interpolate_quat_batch(const struct QuaternionPointDefinition *point_definition,
                                   const float *times,
                                   struct WrapQuat *out,
                                   uintptr_t len,
                                   const struct BaseProviderContext *context);

/**
 * Frees a point definition returned by the matching constructor.
 *
 * # Safety
 * - `point_definition` must be null or a pointer returned by the matching
 *   `tracks_make_*_point_definition` function and not already freed.
 */
void tracks_free_quat_point_definition(struct QuaternionPointDefinition *point_definition);

/**
 * Parse a Vector3 point definition from a NUL-terminated UTF-8 JSON document.
 *
 * # Safety
 * - `json` must be a valid, NUL-terminated UTF-8 C string.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
const struct Vector3PointDefinition *tracks_make_vector3_point_definition_from_json(const char *json,
                                                                                    struct BaseProviderContext *context);

/**
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector3PointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct Vector3InterpolationResult tracks_interpolate_vector3(const struct Vector3PointDefinition *point_definition,
                                                             float time,
                                                             struct BaseProviderContext *context);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector3PointDefinition`.
 */
uintptr_t tracks_vector3_count(const struct Vector3PointDefinition *point_definition);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector3PointDefinition`.
 */
bool tracks_vector3_has_base_provider(const struct Vector3PointDefinition *point_definition);

/**
 * Interpolates a Vector3 point definition at each of `len` times, writing the values to `out`.
 * Per-element `is_last` flags are not reported. Null pointers or `len == 0` are a no-op.
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector3PointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `WrapVec3`s.
 */
void tracks_interpolate_vector3_batch(const struct Vector3PointDefinition *point_definition,
                                      const float *times,
                                      struct WrapVec3 *out,
                                      uintptr_t len,
                                      const struct BaseProviderContext *context);

/**
 * Frees a point definition returned by the matching constructor.
 *
 * # Safety
 * - `point_definition` must be null or a pointer returned by the matching
 *   `tracks_make_*_point_definition` function and not already freed.
 */
void tracks_free_vector3_point_definition(struct Vector3PointDefinition *point_definition);

/**
 * Parse a Vector4 point definition from a NUL-terminated UTF-8 JSON document.
 *
 * # Safety
 * - `json` must be a valid, NUL-terminated UTF-8 C string.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
const Vector4PointDefinition *tracks_make_vector4_point_definition_from_json(const char *json,
                                                                             struct BaseProviderContext *context);

/**
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector4PointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct Vector4InterpolationResult tracks_interpolate_vector4(const Vector4PointDefinition *point_definition,
                                                             float time,
                                                             struct BaseProviderContext *context);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector4PointDefinition`.
 */
uintptr_t tracks_vector4_count(const Vector4PointDefinition *point_definition);

/**
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector4PointDefinition`.
 */
bool tracks_vector4_has_base_provider(const Vector4PointDefinition *point_definition);

/**
 * Interpolates a Vector4 point definition at each of `len` times, writing the values to `out`.
 * Per-element `is_last` flags are not reported. Null pointers or `len == 0` are a no-op.
 *
 * # Safety
 * - `point_definition` must be a valid pointer to a `Vector4PointDefinition`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `WrapVec4`s.
 */
void tracks_interpolate_vector4_batch(const Vector4PointDefinition *point_definition,
                                      const float *times,
                                      struct WrapVec4 *out,
                                      uintptr_t len,
                                      const struct BaseProviderContext *context);

/**
 * Frees a point definition returned by the matching constructor.
 *
 * # Safety
 * - `point_definition` must be null or a pointer returned by the matching
 *   `tracks_make_*_point_definition` function and not already freed.
 */
void tracks_free_vector4_point_definition(Vector4PointDefinition *point_definition);

PathProperty *path_property_create(void);

/**
 * Create a standalone path property with a known value type.
 *
 * The type must match the point definitions later assigned with
 * `path_property_init`. Use this instead of [`path_property_create`] when the
 * path is not owned by a track.
 *
 * # Safety
 * - The returned pointer is owned by the caller and must be freed with
 *   `path_property_free`.
 */
PathProperty *path_property_create_typed(WrapBaseValueType ty);

/**
 * # Safety
 * - `ptr` must be null or a valid pointer to a `PathProperty`.
 */
void path_property_finish(PathProperty *ptr);

/**
 * # Safety
 * - `ptr` must be null or a valid, null-terminated C string.
 */
PropertyNames string_to_property_name(const char *ptr);

/**
 * # Safety
 * - `ptr` must be a valid pointer to a `PathProperty` created by `path_property_create`.
 * - After calling this function the `PathProperty` remains owned by the caller; this function only performs finalization.
 */
void path_property_init(PathProperty *ptr,
                        struct BasePointDefinition *new_point_data);

/**
 * # Safety
 * - `ptr` must be a valid pointer to a `PathProperty`.
 * - `new_point_data`, if non-null, must point to a valid `BasePointDefinition` and ownership of its contents may be moved.
 *
 * Consumes the path property and frees its memory.
 */
void path_property_free(PathProperty *ptr);

/**
 * # Safety
 * - `ptr` must be a pointer previously returned by `path_property_create` and not already freed.
 * - Passing null is a no-op.
 */
float path_property_get_time(const PathProperty *ptr);

/**
 * # Safety
 * - `ptr` must be a valid pointer to a `PathProperty`.
 */
void path_property_set_time(PathProperty *ptr, float time);

/**
 * # Safety
 * - `ptr` must be a valid, non-null pointer to a `PathProperty`.
 */
struct CValueNullable path_property_interpolate(PathProperty *ptr,
                                                float time,
                                                const struct BaseProviderContext *context);

/**
 * Samples a path property at each of `len` times (objects' lifetimes), writing the values to `out`.
 * Returns `false` and writes nothing if the path has no points, or if any pointer is null.
 *
 * # Safety
 * - `ptr` must be a valid pointer to a `PathProperty`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `WrapBaseValue`s.
 */
bool path_property_interpolate_batch(const PathProperty *ptr,
                                     const float *times,
                                     struct WrapBaseValue *out,
                                     uintptr_t len,
                                     const struct BaseProviderContext *context);

/**
 * # Safety
 * - `ptr` must be a valid pointer to a `PathProperty`.
 * - `context` must be a valid pointer to a `BaseProviderContext` for the duration of the call.
 */
WrapBaseValueType path_property_get_type(const PathProperty *ptr);

/**
 * # Safety
 * - `ptr` may be null; if non-null it must point to a valid `PathProperty`.
 */
WrapBaseValueType property_get_type(const struct ValueProperty *ptr);

/**
 * # Safety
 * - `ptr` may be null; if non-null it must point to a valid `ValueProperty`.
 */
struct CValueProperty property_get_value(const struct ValueProperty *ptr);

/**
 * # Safety
 * - `ptr` may be null; if non-null it must point to a valid `ValueProperty`.
 */
struct CTimeUnit property_get_last_updated(const struct ValueProperty *ptr);

struct CTimeUnit get_time(void);

/**
 * Creates a new, empty `TimelineCoroutineManager` and returns a raw pointer to it.
 * The caller is responsible for freeing the memory using `destroy_timeline_coroutine_manager`.
 */
struct TimelineCoroutineManager *create_timeline_coroutine_manager(void);

/**
 * Destroys a `TimelineCoroutineManager` instance, freeing its memory.
 *
 * # Safety
 * - `manager` must be a pointer previously returned by `create_timeline_coroutine_manager` and not already freed.
 * - Passing a null pointer is a no-op.
 */
void destroy_timeline_coroutine_manager(struct TimelineCoroutineManager *manager);

/**
 * Adds an event to the timeline and returns its id, to remove it with `timeline_remove_event`.
 * Events can be added in any order, at any time.
 * When two events on the same property start at the same time, the one added later wins.
 * Returns an invalid id (null track key, `id == UINT64_MAX`) if a pointer is null.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 * - `event_data` must be a pointer returned by `event_data_to_rust`. The data is cloned, so the caller retains ownership.
 */
struct CEventId timeline_add_event(struct TimelineCoroutineManager *manager,
                                   float bpm,
                                   const struct EventData *event_data);

/**
 * Removes the event with `id`, as returned by `timeline_add_event`.
 * Returns false if it was already removed or never existed.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 */
bool timeline_remove_event(struct TimelineCoroutineManager *manager, struct CEventId id);

/**
 * Removes every event on every property of `track_key` that starts in `start_song_time..=end_song_time`.
 * Returns how many events were removed.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 */
uint32_t timeline_remove_events_between(struct TimelineCoroutineManager *manager,
                                        struct TrackKeyFFI track_key,
                                        float start_song_time,
                                        float end_song_time);

/**
 * Removes every event. Properties stay as they are until something else writes them.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 */
void timeline_clear(struct TimelineCoroutineManager *manager);

/**
 * Writes the state at `song_time` into every property that has events.
 * Can be called with any time, in any order, so it can be used to seek backwards.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 * - `tracks_holder` must be a valid pointer to a `TracksHolder` containing every track used by the events.
 */
void timeline_apply(const struct TimelineCoroutineManager *manager,
                    float song_time,
                    const struct BaseProviderContext *context,
                    struct TracksHolder *tracks_holder);

/**
 * Value of an animated property at `song_time`, without writing to any track.
 * Returns a value with `has_value == false` if no event is active, the active event has no
 * point data, `property` is not an `AnimateTrack` event type, or a pointer is null.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 * - `property` must be a valid pointer to a `CEventType` with a valid property id (see `c_event_type_to_rust`).
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct CValueNullable timeline_value_at(const struct TimelineCoroutineManager *manager,
                                        float song_time,
                                        struct TrackKeyFFI track_key,
                                        const struct CEventType *property,
                                        const struct BaseProviderContext *context);

/**
 * Samples a path property at `song_time` (the state of the blend) at the object's lifetime `path_time`.
 * Works the same as `path_property_interpolate`. Returns a value with `has_value == false` if there is
 * no active path, `property` is not an `AssignPathAnimation` event type, or a pointer is null.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 * - `property` must be a valid pointer to a `CEventType` with a valid property id (see `c_event_type_to_rust`).
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct CValueNullable timeline_path_interpolate(const struct TimelineCoroutineManager *manager,
                                                float song_time,
                                                struct TrackKeyFFI track_key,
                                                const struct CEventType *property,
                                                float path_time,
                                                const struct BaseProviderContext *context);

/**
 * Blend state of a path property at `song_time`. `exists` is false if no event ever targets
 * the property, `property` is not an `AssignPathAnimation` event type, or a pointer is null.
 *
 * # Safety
 * - `manager` must be a valid pointer to a `TimelineCoroutineManager`.
 * - `property` must be a valid pointer to a `CEventType` with a valid property id (see `c_event_type_to_rust`).
 */
struct CPathBlend timeline_path_blend(const struct TimelineCoroutineManager *manager,
                                      float song_time,
                                      struct TrackKeyFFI track_key,
                                      const struct CEventType *property);

/**
 * Create a new `Track` and return a raw pointer to it.
 *
 * # Safety
 * - The returned pointer is owned by the caller and must be freed with `track_destroy`.
 * - The caller must not free the pointer by other means or use it after calling `track_destroy`.
 * - This function is FFI-safe but the returned pointer is not thread-safe; use from the same thread unless synchronized.
 */
struct Track *track_create(void);

/**
 * Create a new `Track` and return a raw pointer to it.
 *
 * # Safety
 * - The returned pointer is owned by the caller and must be freed with `track_destroy`.
 * - The caller must not free the pointer by other means or use it after calling `track_destroy`.
 * - This function is FFI-safe but the returned pointer is not thread-safe; use from the same thread unless synchronized.
 */
struct Track *track_create_named(const char *name);

/**
 * Consumes the track and frees its memory.
 * Destroy a `Track` previously returned by `track_create`.
 *
 * # Safety
 * - `track` must be a pointer previously returned by `track_create` and not already freed.
 * - Passing a null pointer is a no-op.
 */
void track_destroy(struct Track *track);

/**
 * Reset a track to its default state.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - This function mutates the pointed-to `Track`.
 */
void track_reset(struct Track *track);

/**
 * Set the name of a track from a C string.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `name` must be a valid null-terminated C string pointer.
 * - The function copies the string contents; the caller retains ownership of `name`.
 */
void track_set_name(struct Track *track, const char *name);

/**
 * Return the name of the track as a newly allocated C string.
 *
 * # Safety
 * - The returned pointer is owned by the caller and MUST be freed using `CString::from_raw` on the caller side when no longer needed.
 * - The function may return null on error or if `track` is null.
 */
const char *track_get_name(const struct Track *track);

/**
 * Register a `GameObject` with the track.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `game_object` is passed by value; ensure it is valid according to the `GameObject` ABI.
 */
void track_register_game_object(struct Track *track, struct GameObject game_object);

/**
 * Unregister a `GameObject` from the track.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `game_object` must be a `GameObject` compatible with the track's internal representation.
 */
void track_unregister_game_object(struct Track *track, struct GameObject game_object);

/**
 * Get a pointer to the track's `GameObject` array and write its length to `size`.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `size` must be a valid, non-null pointer to `usize` and will be written to.
 * - The returned pointer is valid while the `Track` is alive and not mutated; do not hold it across mutations that can reallocate.
 */
const struct GameObject *track_get_game_objects(const struct Track *track,
                                                uintptr_t *size);

/**
 * Register a value property with the given id on the track.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `id` must be a valid null-terminated C string.
 * - `property` must be a valid pointer to a `ValueProperty`; the function clones the value.
 */
void track_register_property(struct Track *track, const char *id, struct ValueProperty *property);

/**
 * Get a mutable pointer to a registered `ValueProperty` by id.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `id` must be a valid null-terminated C string.
 * - The returned pointer is valid while the property remains registered and the `Track` is not mutated in a way that invalidates it.
 */
struct ValueProperty *track_get_property(struct Track *track,
                                         const char *id);

/**
 * Get a mutable pointer to a predefined property by `PropertyNames`.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - The returned pointer is valid while the property remains registered; do not hold it across mutating operations.
 */
struct ValueProperty *track_get_property_by_name(struct Track *track,
                                                 PropertyNames id);

/**
 * Get a mutable pointer to a predefined path property by `PropertyNames`.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 */
PathProperty *track_get_path_property_by_name(struct Track *track, PropertyNames id);

/**
 * Register a path property on the track.
 *
 * # Safety
 * - `track` must be a valid pointer to a `Track`.
 * - `id` must be a valid C string.
 * - `property` must be a valid pointer to a `PathProperty`; the property value is moved from the pointer.
 */
void track_register_path_property(struct Track *track,
                                  const char *id,
                                  const PathProperty *property);

/**
 * Get a mutable pointer to a path property by id.
 *
 * # Safety
 * - `track` must be a valid pointer to a `Track`.
 * - `id` must be a valid C string.
 */
PathProperty *track_get_path_property(struct Track *track, const char *id);

/**
 * Return a `CPropertiesMap` with pointers into the track's registered properties.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - The returned pointers are valid only while the `Track` is alive and not mutated in a way that moves or removes the properties.
 * - Do not retain these pointers across calls that might mutate the track.
 */
struct CPropertiesMap track_get_properties_map(struct Track *track);

/**
 * Return a `CPathPropertiesMap` with pointers into the track's path properties.
 *
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - Returned pointers are valid only while the track's path properties remain in-place.
 */
struct CPathPropertiesMap track_get_path_properties_map(struct Track *track);

/**
 * Return a `CPropertiesValues` with the current values of the track's properties.
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - The returned struct contains copies of the current property values.
 */
struct CPropertiesValues track_get_properties_values(struct Track *track);

/**
 * Copy the current property values of `len` tracks in one call: `out[i]` receives the
 * values of `tracks[i]`, and a null entry yields empty values.
 *
 * Does nothing if `tracks` or `out` is null.
 *
 * # Safety
 * - `tracks` must point to `len` entries, each null or a valid pointer to a `Track`.
 * - `out` must point to `len` writable `CPropertiesValues`.
 */
void tracks_get_properties_values_batch(const struct Track *const *tracks,
                                        uintptr_t len,
                                        struct CPropertiesValues *out);

/**
 * Return a `CPathPropertiesValues` with the interpolated values of the track's path properties at the given time.
 * # Safety
 * - `track` must be a valid, non-null pointer to a `Track`.
 * - `ctx` must be a valid, non-null pointer to a `BaseProviderContext`.
 *
 * - The returned struct contains copies of the interpolated property values.
 */
struct CPathPropertiesValues track_get_path_properties_values(struct Track *track,
                                                              float time,
                                                              const struct BaseProviderContext *ctx);

/**
 * Interpolate a track's path properties at `len` times in one call, for example
 * once per object on the track: `out[i]` receives the values at `times[i]`.
 *
 * Does nothing if any pointer is null.
 *
 * # Safety
 * - `track` must be a valid pointer to a `Track`, and `ctx` to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `CPathPropertiesValues`.
 */
void track_get_path_properties_values_batch(const struct Track *track,
                                            const float *times,
                                            uintptr_t len,
                                            const struct BaseProviderContext *ctx,
                                            struct CPathPropertiesValues *out);

/**
 * Interpolate standalone path-property maps (objects' own `animation`) in one call:
 * `out[i]` receives the values of `maps[i]` at `times[i]`, and a null map yields empty values.
 *
 * Does nothing if any array pointer or `ctx` is null.
 *
 * # Safety
 * - `maps` must point to `len` entries, each null or a valid pointer to a `PathPropertiesMap`.
 * - `ctx` must be a valid pointer to a `BaseProviderContext`.
 * - `times` must point to `len` readable floats, and `out` to `len` writable `CPathPropertiesValues`.
 */
void path_properties_maps_get_values_batch(const struct PathPropertiesMap *const *maps,
                                           const float *times,
                                           uintptr_t len,
                                           const struct BaseProviderContext *ctx,
                                           struct CPathPropertiesValues *out);

/**
 * Register a C callback to be invoked when a game object is added/removed.
 *
 * # Safety
 * - `track` must be a valid pointer to a `Track`.
 * - `callback` and `user_data` must remain valid for as long as the callback may be invoked.
 * - The returned pointer is an opaque handle to the stored Rust closure; it must be removed with `track_remove_game_object_callback`.
 * - The callback is invoked on the Rust side; ensure `callback` is safe to call from Rust execution context.
 *
 * - the callback signature is `extern "C" fn(GameObject, bool, *mut c_void)` where the bool indicates if the object was added (true) or removed (false).
 */
void (**track_register_game_object_callback(struct Track *track,
                                            CGameObjectCallback callback,
                                            void *user_data))(struct GameObject, bool);

/**
 * Remove a previously registered game object callback.
 *
 * # Safety
 * - `track` must be a valid pointer to a `Track`.
 * - `callback` must be a pointer previously returned by `track_register_game_object_callback`.
 * - After calling this function the `callback` pointer must not be used again.
 */
void track_remove_game_object_callback(struct Track *track, void (**callback)(struct GameObject,
                                                                              bool));

/**
 * Parse a map of path properties (e.g. an object's `animation` field,
 * `{"offsetPosition": [[...]], "dissolve": "NamedDef", ...}`) from a NUL-terminated UTF-8
 * JSON document. `null` values and empty arrays are skipped.
 *
 * Built-in properties get their value type from the defaults. Any other (custom) property
 * must be listed in `custom_names` / `custom_types` (parallel arrays of `custom_len` entries);
 * an unlisted custom property is an error.
 *
 * `named_point_defs_json` is the beatmap's `pointDefinitions` object
 * (`{ "name": [[...], ...] }`); it resolves properties written as a name. May be null.
 *
 * Returns an owned map to free with `path_properties_map_free`, or null on error with the
 * last error set (see `tracks_rs_take_last_error`).
 *
 * # Safety
 * - `json` must be a valid NUL-terminated C string.
 * - `custom_names` must point to `custom_len` valid NUL-terminated C strings and
 *   `custom_types` to `custom_len` values; both may be null when `custom_len == 0`.
 * - `named_point_defs_json` must be null or a valid NUL-terminated C string.
 * - `context` must be a valid pointer to a `BaseProviderContext`.
 */
struct PathPropertiesMap *path_properties_map_from_json(const char *json,
                                                        const char *const *custom_names,
                                                        const WrapBaseValueType *custom_types,
                                                        uintptr_t custom_len,
                                                        struct BaseProviderContext *context,
                                                        const char *named_point_defs_json);

/**
 * Free a map returned by `path_properties_map_from_json`. Null is a no-op.
 *
 * # Safety
 * - `map` must be null or a pointer returned by `path_properties_map_from_json` and not already freed.
 * - Property pointers obtained from it must not be used afterwards.
 */
void path_properties_map_free(struct PathPropertiesMap *map);

/**
 * Return a `CPathPropertiesMap` with pointers into `map`'s built-in path properties.
 *
 * # Safety
 * - `map` must be a valid pointer to a `PathPropertiesMap`.
 * - Returned pointers are valid only until `map` is freed.
 */
struct CPathPropertiesMap path_properties_map_get_builtins(struct PathPropertiesMap *map);

/**
 * Get a mutable pointer to a built-in path property of `map` by `PropertyNames`.
 * Returns null if `id` is not a path property.
 *
 * # Safety
 * - `map` must be a valid pointer to a `PathPropertiesMap`.
 * - The returned pointer is valid only until `map` is freed.
 */
PathProperty *path_properties_map_get_by_name(struct PathPropertiesMap *map, PropertyNames id);

/**
 * Get a mutable pointer to a path property of `map` by id (built-in or custom).
 * Returns null if `map` has no such property.
 *
 * # Safety
 * - `map` must be a valid pointer to a `PathPropertiesMap`.
 * - `id` must be a valid NUL-terminated C string.
 * - The returned pointer is valid only until `map` is freed.
 */
PathProperty *path_properties_map_get(struct PathPropertiesMap *map, const char *id);

/**
 * Create a new `TracksHolder` and return a raw pointer to it.
 */
struct TracksHolder *tracks_holder_create(void);

/**
 * Destroy a `TracksHolder` previously returned by `tracks_holder_create`.
 *
 * # Safety
 * - `holder` must be null or a pointer returned by `tracks_holder_create` that has not been destroyed yet.
 * - `holder` and any track pointers obtained from it must not be used after this call.
 */
void tracks_holder_destroy(struct TracksHolder *holder);

/**
 * Add a `Track` to the holder. Takes ownership of the `Track` pointer passed in.
 * Returns a `TrackKeyFFI` identifying the inserted track, or null-equivalent on error.
 *
 * # Safety
 * - `holder` must be null or a valid pointer to a `TracksHolder`.
 * - `track` must be null or a pointer returned by `track_create_named` (or `track_create`); ownership moves to the holder, so it must not be used or freed afterwards.
 */
struct TrackKeyFFI tracks_holder_add_track(struct TracksHolder *holder,
                                           struct Track *track);

/**
 * Get an immutable pointer to a `Track` by `TrackKeyFFI`.
 *
 * # Safety
 * - `holder` must be null or a valid pointer to a `TracksHolder`.
 * - The returned pointer is only valid until the holder is next mutated or destroyed.
 */
const struct Track *tracks_holder_get_track(const struct TracksHolder *holder,
                                            struct TrackKeyFFI key);

/**
 * Get a mutable pointer to a `Track` by `TrackKeyFFI`.
 *
 * # Safety
 * - `holder` must be null or a valid pointer to a `TracksHolder`.
 * - The returned pointer is only valid until the holder is next mutated or destroyed.
 */
struct Track *tracks_holder_get_track_mut(struct TracksHolder *holder, struct TrackKeyFFI key);

/**
 * Look up a track by name and return a pointer to it (const).
 *
 * # Safety
 * - `holder` must be null or a valid pointer to a `TracksHolder`.
 * - `name` must be null or a valid, null-terminated C string.
 * - The returned pointer is only valid until the holder is next mutated or destroyed.
 */
const struct Track *tracks_holder_get_track_by_name(const struct TracksHolder *holder,
                                                    const char *name);

/**
 * Get the `TrackKeyFFI` for a track with the given name, or null-equivalent if not found.
 *
 * # Safety
 * - `holder` must be null or a valid pointer to a `TracksHolder`.
 * - `name` must be null or a valid, null-terminated C string.
 */
struct TrackKeyFFI tracks_holder_get_track_key(struct TracksHolder *holder, const char *name);

/**
 * Return number of tracks in the holder.
 *
 * # Safety
 * - `holder` must be null or a valid pointer to a `TracksHolder`.
 */
uintptr_t tracks_holder_count(const struct TracksHolder *holder);

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#ifdef __cplusplus
}  // namespace ffi
}  // namespace Tracks
#endif  // __cplusplus

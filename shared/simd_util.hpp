#pragma once

/**
 * Hand-written SIMD for the per-frame track math, only where the compiler can't do it itself.
 *
 * Element-wise ops (vector add/multiply, sign flips for mirroring) are left as plain code: the
 * compiler already vectorizes those. The quaternion Hamilton product is the exception: its
 * cross terms need lane shuffles + sign flips + broadcast FMAs, which the compiler won't derive
 * from the scalar formula.
 *
 * `details::float4` is a minimal std::simd-style wrapper over `float32x4_t` for writing that.
 * On non-NEON builds none of it exists and `Multiplies` uses Sombrero's operator* (same formula).
 *
 * TODO: Move the NEON quaternion product into Sombrero's FastQuaternion::operator* so every mod
 * gets it, then drop this header.
 */

#include "Vector.h"

#include <concepts>
#include <cstdint>

#if defined(__ARM_NEON) && defined(__aarch64__)
#include <arm_neon.h>
#define TRACKS_SIMD_NEON 1
#else
#define TRACKS_SIMD_NEON 0
#endif

namespace TracksAD::simd {

#if TRACKS_SIMD_NEON

namespace details {

static_assert(sizeof(NEVector::Quaternion) == 4 * sizeof(float), "Quaternion must be 4 packed floats");

/// 4 float lanes in a NEON register. Value type: cheap to copy, all operations return new values.
struct float4 {
  float32x4_t v;

  [[nodiscard]] static float4 From(NEVector::Quaternion const& q) { return { vld1q_f32(&q.x) }; }

  [[nodiscard]] NEVector::Quaternion AsQuaternion() const {
    NEVector::Quaternion result;
    vst1q_f32(&result.x, v);
    return result;
  }

  /// result[k] = this[Ik]
  template <int I0, int I1, int I2, int I3> [[nodiscard]] float4 Shuffle() const {
    return { __builtin_shufflevector(v, v, I0, I1, I2, I3) };
  }

  /// Negates the flagged lanes exactly (sign-bit flip, no multiply).
  template <bool X, bool Y, bool Z, bool W> [[nodiscard]] float4 FlipSigns() const {
    constexpr uint32_t s = 0x80000000u;
    static constexpr uint32_t mask[4] = { X ? s : 0u, Y ? s : 0u, Z ? s : 0u, W ? s : 0u };
    return { vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(v), vld1q_u32(mask))) };
  }

  /// a * b[I], b's lane broadcast
  template <int I> [[nodiscard]] friend float4 MulLane(float4 a, float4 b) {
    return { vmulq_laneq_f32(a.v, b.v, I) };
  }

  /// acc + a * b[I], fused
  template <int I> [[nodiscard]] friend float4 FmaLane(float4 acc, float4 a, float4 b) {
    return { vfmaq_laneq_f32(acc.v, a.v, b.v, I) };
  }
};

/**
 * Hamilton product a * b in Unity's (x, y, z, w) layout (same as Sombrero's QuaternionMultiply):
 *   r = aw * b
 *     + ax * ( bw, -bz,  by, -bx)
 *     + ay * ( bz,  bw, -bx, -by)
 *     + az * (-by,  bx,  bw, -bz)
 */
[[nodiscard]] inline float4 QuatMul(float4 a, float4 b) {
  float4 r = MulLane<3>(b, a);
  r = FmaLane<0>(r, b.Shuffle<3, 2, 1, 0>().FlipSigns<false, true, false, true>(), a);
  r = FmaLane<1>(r, b.Shuffle<2, 3, 0, 1>().FlipSigns<false, false, true, true>(), a);
  r = FmaLane<2>(r, b.Shuffle<1, 0, 3, 2>().FlipSigns<true, false, false, true>(), a);
  return r;
}

} // namespace details

/// Hamilton product, same result as Sombrero's FastQuaternion::operator*.
/// Exact-type template so nothing converts into it implicitly.
template <std::same_as<NEVector::Quaternion> T> [[nodiscard]] inline T Mul(T const& a, T const& b) {
  using details::float4;
  return details::QuatMul(float4::From(a), float4::From(b)).AsQuaternion();
}

#endif

/// Drop-in replacement for std::multiplies<> in folds like Animation::Combine: uses the SIMD
/// overload above when there is one, the type's own operator* otherwise.
struct Multiplies {
  template <typename T> [[nodiscard]] T operator()(T const& a, T const& b) const {
    if constexpr (requires { Mul(a, b); }) {
      return Mul(a, b);
    } else {
      return a * b;
    }
  }
};

} // namespace TracksAD::simd

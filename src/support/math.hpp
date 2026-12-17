//----------------------------------------
// File:      math.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include <array>
#include <numbers>

//----------------------------------------
// A point or a direction in the level
//----------------------------------------
struct Vec3 {
  float x, y, z;

  //----------------------------------------
  // Adds two vectors
  //----------------------------------------
  friend constexpr Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
  }

  //----------------------------------------
  // The way from b to a
  //----------------------------------------
  friend constexpr Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
  }

  //----------------------------------------
  // Length of one vector in the direction of the other, if that one has the length 1
  //----------------------------------------
  friend constexpr float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
  }
};

//----------------------------------------
// The smaller number. There is no standard math library in the game that we could use.
//----------------------------------------
constexpr float min(float a, float b) {
  return a < b ? a : b;
}

//----------------------------------------
// The larger number
//----------------------------------------
constexpr float max(float a, float b) {
  return a > b ? a : b;
}

//----------------------------------------
// The nearest number in a range
//----------------------------------------
constexpr float clamp(float value, float low, float high) {
  return max(low, min(high, value));
}

//----------------------------------------
// The number without its sign
//----------------------------------------
constexpr float absolute(float value) {
  return value < 0.0f ? -value : value;
}

//----------------------------------------
// The processor has an instruction for it
//----------------------------------------
inline float square_root(float value) {
  return __builtin_sqrtf(value);
}

//----------------------------------------
// Length of a vector
//----------------------------------------
inline float length(Vec3 v) {
  return square_root(dot(v, v));
}

//----------------------------------------
// Larger numbers make no sense, neither as a position in the level nor as an angle
//----------------------------------------
inline constexpr float largest_sane_number = 1'000'000.0f;

//----------------------------------------
// False for NaN, which the game's memory can contain while a level loads
//----------------------------------------
constexpr bool is_sane(float value) {
  return absolute(value) < largest_sane_number;
}

//----------------------------------------
// Is the vector short in every direction? Also false for NaN.
//----------------------------------------
constexpr bool within(Vec3 v, float limit) {
  return absolute(v.x) < limit && absolute(v.y) < limit && absolute(v.z) < limit;
}

//----------------------------------------
// Angles in degrees
//----------------------------------------
inline constexpr float full_turn = 360.0f;
inline constexpr float half_turn = full_turn / 2;
inline constexpr float quarter_turn = full_turn / 4;
inline constexpr float eighth_turn = full_turn / 8;

//----------------------------------------
// Angle in the range of half a turn to both sides: -180 to 180 degrees
//----------------------------------------
constexpr float wrap_degrees(float angle) {
  if (not is_sane(angle)) return 0.0f;
  while (angle > half_turn) angle -= full_turn;
  while (angle < -half_turn) angle += full_turn;
  return angle;
}

//----------------------------------------
// The numbers behind atan2_degrees()
// The arctangent is the sum t - t^3/3 + t^5/5 - t^7/7 + ... 
// It gets accurate quickly if t is small.
//----------------------------------------
namespace arctangent {
  //----------------------------------------
  // The error of the result, in degrees, is smaller than this
  //----------------------------------------
  inline constexpr double accuracy = 0.0001;

  //----------------------------------------
  // How many degrees a radian has
  //----------------------------------------
  consteval double degrees_per_radian() {
    return half_turn / std::numbers::pi;
  }

  //----------------------------------------
  // Tangent of an angle, as the sum for the sine divided by the sum for the cosine.
  // It ends when the next part is too small to change anything.
  //----------------------------------------
  consteval double tangent(double degrees) {
    const double angle = degrees / degrees_per_radian();
    double sine = 0.0;
    double cosine = 0.0;
    double term = 1.0; // angle^n / n!
    for (int n = 0; 1.0 + term > 1.0; term *= angle / ++n) {
      const double sign = n % 4 < 2 ? 1.0 : -1.0;
      (n % 2 == 0 ? cosine : sine) += sign * term;
    }
    return sine / cosine;
  }

  //----------------------------------------
  // Up to this value, the sum is used directly. Above it, the angle to the diagonal (45 degrees) is smaller.
  //----------------------------------------
  inline constexpr float largest_input = static_cast<float>(tangent(eighth_turn / 2));

  //----------------------------------------
  // How many parts of the sum are needed. The error is smaller than the first part that is left out.
  //----------------------------------------
  consteval int count_terms() {
    int count = 0;
    double power = largest_input;
    while (power / (2 * count + 1) * degrees_per_radian() > accuracy) {
      power *= largest_input * largest_input;
      ++count;
    }
    return count;
  }

  //----------------------------------------
  // The factors 1, -1/3, 1/5, -1/7, ... They also convert the result to degrees.
  //----------------------------------------
  consteval std::array<float, count_terms()> calculate_factors() {
    std::array<float, count_terms()> factors{};
    double sign = 1.0;
    for (int i = 0; i < count_terms(); ++i, sign = -sign)
      factors[i] = static_cast<float>(sign * degrees_per_radian() / (2 * i + 1));
    return factors;
  }
  inline constexpr auto factors = calculate_factors();

  //----------------------------------------
  // The sum, for values up to largest_input
  //----------------------------------------
  constexpr float small_angle(float t) {
    float sum = 0.0f;
    for (int i = count_terms() - 1; i >= 0; --i) sum = sum * t * t + factors[i];
    return sum * t;
  }
} // namespace arctangent

//----------------------------------------
// Direction of the point (x, y) in degrees.
// First the angle to the nearest axis is calculated,
// then the other directions follow from it
//----------------------------------------
constexpr float atan2_degrees(float y, float x) {
  const float ax = absolute(x);
  const float ay = absolute(y);
  if (ax == 0.0f && ay == 0.0f) return 0.0f;

  const float t = min(ax, ay) / max(ax, ay);
  float angle = t > arctangent::largest_input? 
    eighth_turn + arctangent::small_angle((t - 1.0f) / (t + 1.0f))
    : arctangent::small_angle(t);
  if (ay > ax) angle = quarter_turn - angle;
  if (x < 0.0f) angle = half_turn - angle;
  return y < 0.0f ? -angle : angle;
}

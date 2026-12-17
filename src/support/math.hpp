// A little math. There is no standard math library in the game that we could use.
#pragma once

struct Vec3 {
    float x, y, z;

    friend constexpr Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    friend constexpr Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    friend constexpr float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
};

constexpr float min(float a, float b) { return a < b ? a : b; }
constexpr float max(float a, float b) { return a > b ? a : b; }
constexpr float clamp(float value, float low, float high) { return max(low, min(high, value)); }
constexpr float absolute(float value) { return value < 0.F ? -value : value; }
inline float square_root(float value) { return __builtin_sqrtf(value); }
inline float length(Vec3 v) { return square_root(dot(v, v)); }

// These are false for NaN, which the game's memory can contain while a level loads.
constexpr bool is_sane(float value) { return value > -1e6F && value < 1e6F; }
constexpr bool within(Vec3 v, float limit) {
    return absolute(v.x) < limit && absolute(v.y) < limit && absolute(v.z) < limit;
}

// Angle in the range -180 to 180 degrees.
constexpr float wrap_degrees(float angle) {
    if (!is_sane(angle)) return 0.F;
    while (angle > 180.F) angle -= 360.F;
    while (angle < -180.F) angle += 360.F;
    return angle;
}

// Direction of the point (x, y) in degrees.
constexpr float atan2_degrees(float y, float x) {
    const float ax = absolute(x);
    const float ay = absolute(y);
    const float larger = max(ax, ay);
    if (larger < 1e-6F) return 0.F;

    float t = min(ax, ay) / larger;
    float angle = 0.F;
    if (t > .41421356F) { // tan(22.5 degrees): the polynomial is only good for small values
        t = (t - 1.F) / (t + 1.F);
        angle = .78539816F;
    }
    const float z = t * t;
    angle += t + t * z * (-.333329491539F + z * (.199777106478F + z * (-.138776856032F + z * .0805374449538F)));
    if (ay > ax) angle = 1.57079633F - angle;
    if (x < 0.F) angle = 3.14159265F - angle;
    angle *= 57.2957795F;
    return y < 0.F ? -angle : angle;
}

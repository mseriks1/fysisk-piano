// pmath.h - minimal math layer.
// Native builds use <cmath>. Freestanding WebAssembly builds (no libc) use the
// small implementations below. Only used at init / note-on time and in the
// hammer contact solver, so accuracy matters more than speed.
#pragma once

#ifndef PIANO_FREESTANDING
#include <cmath>
namespace pm {
inline double exp(double x) { return std::exp(x); }
inline double log(double x) { return std::log(x); }
inline double pow(double x, double y) { return std::pow(x, y); }
inline double sin(double x) { return std::sin(x); }
inline double cos(double x) { return std::cos(x); }
inline double atan2(double y, double x) { return std::atan2(y, x); }
inline double sqrt(double x) { return std::sqrt(x); }
inline double floor(double x) { return std::floor(x); }
inline double fabs(double x) { return std::fabs(x); }
}  // namespace pm
#else
namespace pm {
constexpr double PI = 3.14159265358979323846;
constexpr double LN2 = 0.69314718055994530942;

inline double sqrt(double x) { return __builtin_sqrt(x); }
inline double floor(double x) { return __builtin_floor(x); }
inline double fabs(double x) { return __builtin_fabs(x); }

inline double exp(double x) {
  if (x < -700.0) return 0.0;
  if (x > 700.0) x = 700.0;
  // x = k*ln2 + r, |r| <= ln2/2
  double kf = floor(x / LN2 + 0.5);
  double r = x - kf * LN2;
  // Taylor series for e^r, |r| < 0.35
  double term = 1.0, sum = 1.0;
  for (int i = 1; i < 20; ++i) {
    term *= r / i;
    sum += term;
  }
  long long k = (long long)kf;
  // scale by 2^k via repeated multiplication (k is bounded by ~1010)
  double s = 1.0, b = (k >= 0) ? 2.0 : 0.5;
  long long n = (k >= 0) ? k : -k;
  while (n) {
    if (n & 1) s *= b;
    b *= b;
    n >>= 1;
  }
  return sum * s;
}

inline double log(double x) {
  if (x <= 0.0) return -1e300;
  // reduce to m in [0.75, 1.5)
  int e = 0;
  while (x >= 1.5) { x *= 0.5; ++e; }
  while (x < 0.75) { x *= 2.0; --e; }
  // log(x) = 2 atanh((x-1)/(x+1))
  double y = (x - 1.0) / (x + 1.0), y2 = y * y;
  double term = y, sum = 0.0;
  for (int i = 1; i < 40; i += 2) {
    sum += term / i;
    term *= y2;
  }
  return 2.0 * sum + e * LN2;
}

inline double pow(double x, double y) {
  if (x <= 0.0) return 0.0;
  return exp(y * log(x));
}

inline double sin(double x) {
  // reduce to [-pi, pi]
  double k = floor(x / (2.0 * PI) + 0.5);
  x -= k * 2.0 * PI;
  // further reduce to [-pi/2, pi/2]
  if (x > PI / 2) x = PI - x;
  else if (x < -PI / 2) x = -PI - x;
  double x2 = x * x, term = x, sum = x;
  for (int i = 1; i < 12; ++i) {
    term *= -x2 / ((2 * i) * (2 * i + 1));
    sum += term;
  }
  return sum;
}

inline double cos(double x) { return sin(x + PI / 2); }

inline double atan(double x) {
  // range reduction: atan(x) = pi/2 - atan(1/x) for |x|>1
  bool inv = false, neg = false;
  if (x < 0) { x = -x; neg = true; }
  if (x > 1.0) { x = 1.0 / x; inv = true; }
  // atan(x) = 2 atan(x / (1 + sqrt(1+x^2))) halves the argument
  double t = x / (1.0 + sqrt(1.0 + x * x));
  t = t / (1.0 + sqrt(1.0 + t * t));
  double t2 = t * t, term = t, sum = 0.0;
  for (int i = 1; i < 26; i += 2) {
    sum += term / i;
    term *= -t2;
  }
  double r = 4.0 * sum;
  if (inv) r = PI / 2 - r;
  return neg ? -r : r;
}

inline double atan2(double y, double x) {
  if (x > 0) return atan(y / x);
  if (x < 0) return (y >= 0) ? atan(y / x) + PI : atan(y / x) - PI;
  if (y > 0) return PI / 2;
  if (y < 0) return -PI / 2;
  return 0.0;
}
}  // namespace pm
#endif

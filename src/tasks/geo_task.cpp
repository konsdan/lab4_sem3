#include "tasks/geo_task.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <random>
#include <thread>
#include <vector>

#include "util/stopwatch.hpp"

namespace {

constexpr double k_pi = std::numbers::pi_v<double>;
constexpr double k_earth_radius_km = 6371.0;

double deg_to_rad(double deg) { return deg * k_pi / 180.0; }

}  // namespace

double haversine_km(const GeoPoint& a, const GeoPoint& b) {
  const double lat1 = deg_to_rad(a.latitude);
  const double lat2 = deg_to_rad(b.latitude);
  const double dlat = deg_to_rad(b.latitude - a.latitude);
  const double dlon = deg_to_rad(b.longitude - a.longitude);
  const double sin_dlat = std::sin(dlat / 2.0);
  const double sin_dlon = std::sin(dlon / 2.0);
  const double h = sin_dlat * sin_dlat +
                   std::cos(lat1) * std::cos(lat2) * sin_dlon * sin_dlon;
  return 2.0 * k_earth_radius_km * std::asin(std::sqrt(h));
}

std::vector<GeoPoint> generate_geo_points(std::size_t count, unsigned seed) {
  std::mt19937 rng(seed);
  std::uniform_real_distribution<double> lon(-180.0, 180.0);
  std::uniform_real_distribution<double> lat(-90.0, 90.0);

  std::vector<GeoPoint> points(count);
  for (auto& p : points) {
    p.longitude = lon(rng);
    p.latitude = lat(rng);
  }
  return points;
}

GeoResult find_nearest_single(const std::vector<GeoPoint>& points,
                              const GeoPoint& target) {
  GeoResult best;
  best.distance_km = std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < points.size(); ++i) {
    const double d = haversine_km(points[i], target);
    if (d < best.distance_km) {
      best.distance_km = d;
      best.nearest = points[i];
      best.index = i;
    }
  }
  return best;
}

GeoResult find_nearest_multi(const std::vector<GeoPoint>& points,
                             const GeoPoint& target, std::size_t thread_count) {
  if (thread_count == 0) thread_count = 1;
  if (thread_count > points.size()) thread_count = points.size();
  if (thread_count == 0) {
    GeoResult empty;
    empty.distance_km = std::numeric_limits<double>::infinity();
    return empty;
  }

  std::vector<GeoResult> partial(thread_count);
  std::vector<std::thread> workers;
  workers.reserve(thread_count);

  const std::size_t chunk = (points.size() + thread_count - 1) / thread_count;

  for (std::size_t t = 0; t < thread_count; ++t) {
    const std::size_t begin = t * chunk;
    const std::size_t end = std::min(begin + chunk, points.size());
    workers.emplace_back([&, t, begin, end] {
      GeoResult local;
      local.distance_km = std::numeric_limits<double>::infinity();
      for (std::size_t i = begin; i < end; ++i) {
        const double d = haversine_km(points[i], target);
        if (d < local.distance_km) {
          local.distance_km = d;
          local.nearest = points[i];
          local.index = i;
        }
      }
      partial[t] = local;
    });
  }
  for (auto& w : workers) w.join();

  GeoResult best;
  best.distance_km = std::numeric_limits<double>::infinity();
  for (const auto& p : partial) {
    if (p.distance_km < best.distance_km) best = p;
  }
  return best;
}

GeoTaskOutput run_geo_task(const std::vector<GeoPoint>& points,
                           const GeoPoint& target, std::size_t thread_count) {
  GeoTaskOutput out;
  out.timing.point_count = points.size();
  out.timing.thread_count = thread_count;

  StopWatch sw;

  sw.start();
  out.single_result = find_nearest_single(points, target);
  sw.stop();
  out.timing.single_ms = sw.elapsed_ms();

  sw.reset();
  sw.start();
  out.multi_result = find_nearest_multi(points, target, thread_count);
  sw.stop();
  out.timing.multi_ms = sw.elapsed_ms();

  return out;
}
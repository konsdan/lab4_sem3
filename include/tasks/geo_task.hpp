#pragma once

#include <cstddef>
#include <vector>

struct GeoPoint {
  double longitude = 0.0;
  double latitude = 0.0;
};

struct GeoResult {
  GeoPoint nearest{};
  double distance_km = 0.0;
  std::size_t index = 0;
};

struct GeoTiming {
  double single_ms = 0.0;
  double multi_ms = 0.0;
  std::size_t thread_count = 0;
  std::size_t point_count = 0;
};

struct GeoTaskOutput {
  GeoTiming timing;
  GeoResult single_result;
  GeoResult multi_result;
};

// генерирует равномерно распределенные географические точки
std::vector<GeoPoint> generate_geo_points(std::size_t count,
                                          unsigned seed = 42);
// вычисляет расстояние по дуге большого круга в километрах с использованием
// формулы гаверсинусов
double haversine_km(const GeoPoint& a, const GeoPoint& b);

// находит точку, ближайшую к целевой; однопоточный вариант
GeoResult find_nearest_single(const std::vector<GeoPoint>& points,
                              const GeoPoint& target);

// находит точку, ближайшую к целевой, с использованием нескольких потоков
GeoResult find_nearest_multi(const std::vector<GeoPoint>& points,
                             const GeoPoint& target, std::size_t thread_count);

// выполняет оба подхода и возвращает время выполнения и результаты
GeoTaskOutput run_geo_task(const std::vector<GeoPoint>& points,
                           const GeoPoint& target, std::size_t thread_count);
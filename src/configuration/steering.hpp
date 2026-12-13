#pragma once

#include "config.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>

class SteeringCenter {
public:
  explicit SteeringCenter(const std::filesystem::path& path) : path_(path) {
    if (!std::filesystem::exists(path_)) return;
    std::ifstream input(path_);
    double saved;
    char extra;
    if (!(input >> saved) || (input >> extra) || !valid(saved))
      throw std::runtime_error("Invalid steering calibration in " + path_.string());
    value_ = saved;
  }

  double value() const { return value_; }

  void save(double position) {
    if (!valid(position)) throw std::runtime_error("Center outside calibration range");
    // Replace the previous calibration only after the new file is complete.
    const auto temp = path_.string() + ".tmp";
    std::ofstream output(temp);
    output << std::setprecision(std::numeric_limits<double>::max_digits10) << position << '\n';
    output.close();
    if (!output) throw std::runtime_error("Cannot write steering calibration");
    std::filesystem::rename(temp, path_);
    value_ = position;
  }

private:
  static bool valid(double position) {
    return std::isfinite(position) && std::abs(position - config.CENTER) <= config.MAX_TURN &&
      position >= config.MAX_TURN && position <= config.STEER_PWM_ANGLE_RANGE_DEG - config.MAX_TURN;
  }

  std::filesystem::path path_;
  double value_ = config.CENTER;
};

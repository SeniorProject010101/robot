#include "../src/configuration/steering.hpp"
#include <cassert>

int main(int argc, char** argv) {
  assert(argc == 2);
  const std::filesystem::path file = std::filesystem::path(argv[1]) / "center";
  SteeringCenter center(file);
  assert(center.value() == config.CENTER);
  const double adjusted = config.CENTER + 3;
  center.save(adjusted);
  assert(SteeringCenter(file).value() == adjusted);
  for (double invalid : {-1., config.CENTER + config.MAX_TURN + 1, std::nan("")}) {
    try {
      center.save(invalid);
      assert(false);
    } catch (const std::runtime_error&) {
      assert(center.value() == adjusted);
      assert(SteeringCenter(file).value() == adjusted);
    }
  }
  std::ofstream(file) << "invalid";
  try {
    SteeringCenter corrupted(file);
    assert(false);
  } catch (const std::runtime_error&) {}
}

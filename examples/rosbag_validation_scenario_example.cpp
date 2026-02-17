#include "imu_validator/imu_validation_test_framework/rosbag_imu_data_source.hpp"
#include "imu_validator/imu_validation_test_framework/scenario_validator.hpp"
#include "imu_validator/imu_validation_test_framework/validation_scenario_runner.hpp"
#include "imu_validator/imu_validation_test_framework/yaml_platform_profile_provider.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char ** argv)
{
  if (argc < 4) {
    std::cerr
      << "Usage: rosbag_validation_scenario_example <bag_path> <profiles_dir> <profile_id> [imu_topic]"
      << std::endl;
    return 1;
  }

  const std::string bag_path = argv[1];
  const std::string profiles_dir = argv[2];
  const std::string profile_id = argv[3];
  const std::string imu_topic = (argc >= 5) ? argv[4] : "/imu/data";

  using imu_validator::test_framework::ConfiguredImuScenarioValidator;
  using imu_validator::test_framework::RosbagImuDataSource;
  using imu_validator::test_framework::ValidationScenarioRunner;
  using imu_validator::test_framework::YamlPlatformProfileProvider;

  YamlPlatformProfileProvider profile_provider{profiles_dir};
  const auto profile = profile_provider.load_profile(profile_id);

  RosbagImuDataSource source{bag_path, imu_topic};
  ConfiguredImuScenarioValidator validator;
  ValidationScenarioRunner runner;

  const auto result = runner.run(source, profile, validator);

  std::cout << "Data source: " << result.data_source_name << std::endl;
  std::cout << "Profile: " << result.profile_name << std::endl;
  std::cout << "Messages total/pass/warn/fail: " << result.total_messages << "/"
            << result.pass_messages << "/" << result.warn_messages << "/"
            << result.fail_messages << std::endl;

  return 0;
}

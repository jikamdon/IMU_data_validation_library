#include "imu_validator/imu_validation_test_framework/live_topic_imu_data_source.hpp"
#include "imu_validator/imu_validation_test_framework/scenario_validator.hpp"
#include "imu_validator/imu_validation_test_framework/validation_scenario_runner.hpp"
#include "imu_validator/imu_validation_test_framework/yaml_platform_profile_provider.hpp"

#include <rclcpp/rclcpp.hpp>

#include <chrono>
#include <iostream>
#include <string>

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  if (argc < 4) {
    std::cerr
      << "Usage: live_topic_validation_scenario_example <profiles_dir> <profile_id> <sample_limit> [imu_topic] [wait_ms]"
      << std::endl;
    rclcpp::shutdown();
    return 1;
  }

  const std::string profiles_dir = argv[1];
  const std::string profile_id = argv[2];
  const std::size_t sample_limit = static_cast<std::size_t>(std::stoul(argv[3]));
  const std::string imu_topic = (argc >= 5) ? argv[4] : "/imu/data";
  const auto wait_ms = (argc >= 6) ? std::stoll(argv[5]) : 1000LL;

  using imu_validator::test_framework::ConfiguredImuScenarioValidator;
  using imu_validator::test_framework::LiveTopicImuDataSource;
  using imu_validator::test_framework::ValidationScenarioRunner;
  using imu_validator::test_framework::YamlPlatformProfileProvider;

  auto node = std::make_shared<rclcpp::Node>("live_topic_validation_runner");

  YamlPlatformProfileProvider profile_provider{profiles_dir};
  const auto profile = profile_provider.load_profile(profile_id);

  LiveTopicImuDataSource source{
    node,
    imu_topic,
    sample_limit,
    std::chrono::milliseconds(wait_ms)};

  ConfiguredImuScenarioValidator validator;
  ValidationScenarioRunner runner;

  const auto result = runner.run(source, profile, validator);

  std::cout << "Data source: " << result.data_source_name << std::endl;
  std::cout << "Profile: " << result.profile_name << std::endl;
  std::cout << "Messages total/pass/warn/fail: " << result.total_messages << "/"
            << result.pass_messages << "/" << result.warn_messages << "/"
            << result.fail_messages << std::endl;

  rclcpp::shutdown();
  return 0;
}

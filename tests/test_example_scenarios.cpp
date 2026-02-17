#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>

#include <rclcpp/rclcpp.hpp>

#include "imu_validator/imu_validation_test_framework/live_topic_imu_data_source.hpp"
#include "imu_validator/imu_validation_test_framework/rosbag_imu_data_source.hpp"
#include "imu_validator/imu_validation_test_framework/scenario_validator.hpp"
#include "imu_validator/imu_validation_test_framework/validation_scenario_runner.hpp"
#include "imu_validator/imu_validation_test_framework/yaml_platform_profile_provider.hpp"

#if __has_include(<rosbag2_cpp/writer.hpp>)
#include <rclcpp/time.hpp>
#include <rosbag2_cpp/converter_options.hpp>
#include <rosbag2_cpp/writer.hpp>
#include <rosbag2_storage/storage_options.hpp>
#endif

namespace
{
sensor_msgs::msg::Imu make_imu(double gx, double az, int sec)
{
  sensor_msgs::msg::Imu imu;
  imu.header.stamp.sec = sec;
  imu.header.stamp.nanosec = 0;
  imu.orientation.w = 1.0;
  imu.angular_velocity.x = gx;
  imu.angular_velocity.y = 0.0;
  imu.angular_velocity.z = 0.0;
  imu.linear_acceleration.x = 0.0;
  imu.linear_acceleration.y = 0.0;
  imu.linear_acceleration.z = az;
  imu.orientation_covariance = {
    1.0, 0.0, 0.0,
    0.0, 1.0, 0.0,
    0.0, 0.0, 1.0};
  imu.angular_velocity_covariance = imu.orientation_covariance;
  imu.linear_acceleration_covariance = imu.orientation_covariance;
  return imu;
}
}  // namespace

TEST(ExampleScenarioFlows, RosbagScenarioReadsMessagesAndGeneratesValidationOutput)
{
#if __has_include(<rosbag2_cpp/writer.hpp>)
  if (!rclcpp::ok()) {
    rclcpp::init(0, nullptr);
  }

  const auto unique_suffix = std::to_string(
    std::chrono::steady_clock::now().time_since_epoch().count());
  const auto temp_root =
    std::filesystem::temp_directory_path() / ("imu_validator_example_rosbag_" + unique_suffix);
  std::filesystem::create_directories(temp_root);

  const std::string bag_path = (temp_root / "example_flow.db3").string();
  const std::string topic = "/imu/data";

  {
    rosbag2_storage::StorageOptions storage_options;
    storage_options.uri = bag_path;
    storage_options.storage_id = "sqlite3";

    rosbag2_cpp::ConverterOptions converter_options;
    converter_options.input_serialization_format = "cdr";
    converter_options.output_serialization_format = "cdr";

    rosbag2_cpp::Writer writer;
    writer.open(storage_options, converter_options);

    const auto imu = make_imu(0.2, 9.81, 10);
    writer.write(imu, topic, rclcpp::Time(imu.header.stamp));
  }

  imu_validator::test_framework::YamlPlatformProfileProvider provider{TEST_PLATFORM_PROFILE_DIR};
  const auto profile = provider.load_profile("asv");

  imu_validator::test_framework::RosbagImuDataSource source{bag_path, topic};
  imu_validator::test_framework::ConfiguredImuScenarioValidator validator;
  imu_validator::test_framework::ValidationScenarioRunner runner;

  const auto result = runner.run(source, profile, validator);

  EXPECT_EQ(result.data_source_name, "rosbag:" + bag_path + "#" + topic);
  EXPECT_EQ(result.profile_name, "asv");
  EXPECT_EQ(result.total_messages, 1U);
  ASSERT_EQ(result.message_results.size(), 1U);
  EXPECT_FALSE(result.message_results.front().checks.empty());

  std::filesystem::remove_all(temp_root);
#else
  GTEST_SKIP() << "rosbag2_cpp::Writer API unavailable in this build environment.";
#endif
}

TEST(ExampleScenarioFlows, LiveTopicScenarioCollectsMessagesAndGeneratesValidationOutput)
{
  if (!rclcpp::ok()) {
    rclcpp::init(0, nullptr);
  }

  const std::string topic = "/imu/data";
  auto consumer = std::make_shared<rclcpp::Node>("example_live_topic_consumer_test");
  auto producer = std::make_shared<rclcpp::Node>("example_live_topic_producer_test");
  auto publisher = producer->create_publisher<sensor_msgs::msg::Imu>(topic, 10);

  imu_validator::test_framework::YamlPlatformProfileProvider provider{TEST_PLATFORM_PROFILE_DIR};
  const auto profile = provider.load_profile("asv");

  imu_validator::test_framework::LiveTopicImuDataSource source{
    consumer,
    topic,
    5U,
    std::chrono::milliseconds(1200)};

  for (int i = 0; i < 60 && publisher->get_subscription_count() == 0U; ++i) {
    rclcpp::spin_some(consumer);
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  std::thread publisher_thread([&publisher]() {
    for (int i = 0; i < 5; ++i) {
      publisher->publish(make_imu(0.1 * static_cast<double>(i + 1), 9.81, i + 1));
      std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }
  });

  imu_validator::test_framework::ConfiguredImuScenarioValidator validator;
  imu_validator::test_framework::ValidationScenarioRunner runner;
  const auto result = runner.run(source, profile, validator);
  publisher_thread.join();

  EXPECT_EQ(result.data_source_name, "live_topic:" + topic);
  EXPECT_EQ(result.profile_name, "asv");
  EXPECT_EQ(result.total_messages, 5U);
  EXPECT_EQ(result.pass_messages + result.warn_messages + result.fail_messages, 5U);
  ASSERT_EQ(result.message_results.size(), 5U);
  EXPECT_FALSE(result.message_results.front().checks.empty());
}

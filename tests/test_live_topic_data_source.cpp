#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <thread>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/imu.hpp>

#include "imu_validator/imu_validation_test_framework/live_topic_imu_data_source.hpp"

namespace
{
sensor_msgs::msg::Imu make_msg(double gx, int sec)
{
  sensor_msgs::msg::Imu imu;
  imu.header.stamp.sec = sec;
  imu.header.stamp.nanosec = 0;
  imu.orientation.w = 1.0;
  imu.angular_velocity.x = gx;
  imu.linear_acceleration.z = 9.81;
  imu.orientation_covariance = {
    1.0, 0.0, 0.0,
    0.0, 1.0, 0.0,
    0.0, 0.0, 1.0};
  imu.angular_velocity_covariance = imu.orientation_covariance;
  imu.linear_acceleration_covariance = imu.orientation_covariance;
  return imu;
}
}  // namespace

TEST(LiveTopicImuDataSource, CollectsConfiguredBatchFromLiveTopic)
{
  if (!rclcpp::ok()) {
    rclcpp::init(0, nullptr);
  }

  const std::string topic = "/imu/data";
  auto consumer_node = std::make_shared<rclcpp::Node>("live_topic_source_consumer_test");
  auto producer_node = std::make_shared<rclcpp::Node>("live_topic_source_producer_test");

  auto publisher = producer_node->create_publisher<sensor_msgs::msg::Imu>(topic, 10);

  imu_validator::test_framework::LiveTopicImuDataSource source{
    consumer_node,
    topic,
    3U,
    std::chrono::milliseconds(1000)};

  for (int i = 0; i < 50 && publisher->get_subscription_count() == 0U; ++i) {
    rclcpp::spin_some(consumer_node);
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  std::thread publisher_thread([&publisher]() {
    for (int i = 0; i < 3; ++i) {
      publisher->publish(make_msg(static_cast<double>(i + 1), i + 1));
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
  });

  const auto messages = source.load_messages();
  publisher_thread.join();

  ASSERT_EQ(messages.size(), 3U);
  EXPECT_DOUBLE_EQ(messages[0].angular_velocity.x, 1.0);
  EXPECT_DOUBLE_EQ(messages[1].angular_velocity.x, 2.0);
  EXPECT_DOUBLE_EQ(messages[2].angular_velocity.x, 3.0);
}

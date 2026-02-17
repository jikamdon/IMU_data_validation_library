#pragma once

#include "imu_validator/imu_validation_test_framework/imu_data_source.hpp"

#include <chrono>
#include <mutex>
#include <string>
#include <vector>

#include <rclcpp/rclcpp.hpp>

namespace imu_validator::test_framework
{
class LiveTopicImuDataSource : public IImuDataSource
{
public:
  LiveTopicImuDataSource(
    rclcpp::Node::SharedPtr node,
    std::string imu_topic = "/imu/data",
    std::size_t sample_limit = 200U,
    std::chrono::milliseconds max_wait = std::chrono::milliseconds(1000));

  std::string name() const override;
  std::vector<sensor_msgs::msg::Imu> load_messages() const override;

private:
  void on_message(const sensor_msgs::msg::Imu::SharedPtr msg) const;

  rclcpp::Node::SharedPtr node_;
  std::string imu_topic_;
  std::size_t sample_limit_;
  std::chrono::milliseconds max_wait_;

  rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr subscription_;

  mutable std::mutex mutex_;
  mutable std::vector<sensor_msgs::msg::Imu> buffered_messages_;
  mutable bool collect_active_;
};
}  // namespace imu_validator::test_framework

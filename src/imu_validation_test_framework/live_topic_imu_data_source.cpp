#include "imu_validator/imu_validation_test_framework/live_topic_imu_data_source.hpp"

#include <stdexcept>
#include <thread>
#include <utility>

namespace imu_validator::test_framework
{
LiveTopicImuDataSource::LiveTopicImuDataSource(
  rclcpp::Node::SharedPtr node,
  std::string imu_topic,
  std::size_t sample_limit,
  std::chrono::milliseconds max_wait)
: node_(std::move(node)),
  imu_topic_(std::move(imu_topic)),
  sample_limit_(sample_limit),
  max_wait_(max_wait),
  collect_active_(false)
{
  if (!node_) {
    throw std::invalid_argument("LiveTopicImuDataSource requires a valid rclcpp::Node.");
  }

  if (sample_limit_ == 0U) {
    throw std::invalid_argument("LiveTopicImuDataSource sample_limit must be greater than zero.");
  }

  subscription_ = node_->create_subscription<sensor_msgs::msg::Imu>(
    imu_topic_,
    rclcpp::SystemDefaultsQoS(),
    [this](const sensor_msgs::msg::Imu::SharedPtr msg) { on_message(msg); });
}

std::string LiveTopicImuDataSource::name() const
{
  return "live_topic:" + imu_topic_;
}

void LiveTopicImuDataSource::on_message(const sensor_msgs::msg::Imu::SharedPtr msg) const
{
  if (!msg) {
    return;
  }

  std::lock_guard<std::mutex> lock(mutex_);
  if (!collect_active_) {
    return;
  }

  if (buffered_messages_.size() < sample_limit_) {
    buffered_messages_.push_back(*msg);
  }
}

std::vector<sensor_msgs::msg::Imu> LiveTopicImuDataSource::load_messages() const
{
  {
    std::lock_guard<std::mutex> lock(mutex_);
    buffered_messages_.clear();
    collect_active_ = true;
  }

  const auto start = std::chrono::steady_clock::now();
  while (std::chrono::steady_clock::now() - start < max_wait_) {
    rclcpp::spin_some(node_);

    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (buffered_messages_.size() >= sample_limit_) {
        break;
      }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }

  std::vector<sensor_msgs::msg::Imu> out;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    collect_active_ = false;
    out = buffered_messages_;
  }

  if (out.empty()) {
    throw std::runtime_error(
            "No IMU messages were collected from live topic '" + imu_topic_ +
            "' within the configured timeout.");
  }

  return out;
}
}  // namespace imu_validator::test_framework

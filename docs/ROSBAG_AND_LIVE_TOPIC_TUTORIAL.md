# Tutorial: Validate IMU data from rosbag and live `/imu/data`

This tutorial shows a practical, end-to-end workflow for the two common scenarios:

1. **Offline rosbag validation**
2. **Live topic validation from `/imu/data`**

It uses the example executables already provided in this repository.

---

## 0) Prerequisites

- ROS2 Jazzy installed and sourced.
- `colcon` tooling installed.
- This package in a ROS2 workspace.

```bash
source /opt/ros/jazzy/setup.bash
```

---

## 1) Build the package

From your ROS2 workspace root (the directory containing `src/imu_validator`):

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select imu_validator --cmake-args -DBUILD_TESTING=ON
source install/setup.bash
```

---

## 2) Scenario A — Validate IMU data from rosbag

### 2.1 Record or pick a bag

If you already have a bag containing `/imu/data`, use it directly.

To quickly record one:

```bash
source /opt/ros/jazzy/setup.bash
ros2 bag record /imu/data -o imu_capture
```

Stop after a few seconds with `Ctrl+C`.

### 2.2 Run validation example

```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 run imu_validator rosbag_validation_scenario_example \
  /absolute/path/to/imu_capture/imu_capture_0.db3 \
  /absolute/path/to/your_ws/src/imu_validator/config/platform_profiles \
  asv \
  /imu/data
```

### 2.3 What success looks like

You should see output similar to:

- `Data source: rosbag:...#/imu/data`
- `Profile: asv`
- `Messages total/pass/warn/fail: ...`

If no IMU messages are found on that topic, the run fails with a clear error.

---

## 3) Scenario B — Validate live `/imu/data`

### 3.1 Make sure a publisher is running

Check that IMU data is live:

```bash
source /opt/ros/jazzy/setup.bash
ros2 topic hz /imu/data
```

### 3.2 Run live validation example

```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 run imu_validator live_topic_validation_scenario_example \
  /absolute/path/to/your_ws/src/imu_validator/config/platform_profiles \
  asv \
  200 \
  /imu/data \
  1500
```

Arguments:

- `profiles_dir`: directory containing `*.yaml` profile files
- `profile_id`: profile name without extension (e.g., `asv`)
- `sample_limit`: number of IMU messages to collect before validating
- `imu_topic` (optional): defaults to `/imu/data`
- `wait_ms` (optional): max wait time to collect samples

### 3.3 What success looks like

You should see:

- `Data source: live_topic:/imu/data`
- `Profile: asv`
- `Messages total/pass/warn/fail: ...`

If no messages are received within the timeout, the run fails and tells you that no live IMU messages were collected.

---

## 4) Choose profile thresholds for your platform

Profiles live under:

- `config/platform_profiles/asv.yaml`
- `config/platform_profiles/auv.yaml`
- `config/platform_profiles/high_speed_asv.yaml`
- etc.

If you want stricter/looser checks, duplicate one profile and tune the `validator:` values.

---

## 5) Run tests that cover both scenarios

```bash
source /opt/ros/jazzy/setup.bash
colcon test --packages-select imu_validator \
  --ctest-args -R "test_live_topic_data_source|test_example_scenarios" --output-on-failure
colcon test-result --all --verbose
```

These tests verify that:

- rosbag flow ingests IMU data and produces validation checks
- live topic flow ingests IMU samples and produces validation checks

---

## 6) Troubleshooting

- **`No IMU messages were loaded from bag`**:
  - confirm topic name inside bag (`ros2 bag info <bag_path>`)
  - pass the exact topic name as argument 4
- **`No IMU messages were collected from live topic`**:
  - confirm publisher is active (`ros2 topic hz /imu/data`)
  - increase `wait_ms`
  - ensure QoS compatibility with your IMU publisher
- **Profile loading errors**:
  - ensure `profiles_dir` points to the directory containing `*.yaml`
  - ensure the `profile_id` exists (e.g., `asv.yaml` => `asv`)

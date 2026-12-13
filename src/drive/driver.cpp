#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <lgpio.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include "../configuration/steering.hpp"

using Trigger = std_srvs::srv::Trigger;
using geometry_msgs::msg::TwistStamped;

void pwm(const std::string& file, long value) {
  const auto path = std::string(config.PWM_CHIP_PATH) + "/" + file;
  std::ofstream output(path);
  output << value;
  output.close();
  if (!output) throw std::runtime_error("Cannot write " + path);
}

int checkGpio(int result, const std::string& operation) {
  if (result < 0) throw std::runtime_error(operation + ": " + lguErrorText(result));
  return result;
}

class Driver : public rclcpp::Node {
public:
  Driver() : Node(config.NODE_NAME) {
    h_ = checkGpio(lgGpiochipOpen(config.GPIO_CHIP), "Open GPIO chip");
    for (int pin : {config.MOTOR_IN1_PIN, config.MOTOR_IN2_PIN, config.MOTOR_ENABLE_PIN})
      checkGpio(lgGpioClaimOutput(h_, 0, pin, 0), "Claim GPIO " + std::to_string(pin));

    if (!std::filesystem::exists(std::string(config.PWM_CHIP_PATH) + "/" + channel_)) {
      pwm("export", config.STEER_PWM_CHANNEL);
      std::this_thread::sleep_for(std::chrono::milliseconds(config.STEER_PWM_STARTUP_DELAY_MS));
    } else {
      pwm(channel_ + "enable", 0);
    }
    pwm(channel_ + "period", config.STEER_PWM_PERIOD_NS);
    setSteer(center_.value());
    pwm(channel_ + "enable", 1);

    sub_ = create_subscription<TwistStamped>(config.CMD_VEL_TOPIC, config.CMD_VEL_QUEUE_DEPTH,
      [this](TwistStamped::SharedPtr m) { onCmd(*m); });
    timer_ = create_wall_timer(std::chrono::milliseconds(config.WATCHDOG_PERIOD_MS),
      [this] { watchdog(); });
    calibrate_ = create_service<Trigger>("~/set_center",
      [this](Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response) {
        if (drive_ != 0) {
          response->message = "Stop driving before calibrating";
          return;
        }
        try {
          center_.save(steer_);
          response->success = true;
          response->message = "Center saved on Pi";
          RCLCPP_INFO(get_logger(), "Saved steering center %.2f", center_.value());
        } catch (const std::exception& error) {
          response->message = error.what();
        }
      });
    RCLCPP_INFO(get_logger(), "driver ready, steering center %.2f", center_.value());
  }

  ~Driver() override {
    lgGpioWrite(h_, config.MOTOR_IN1_PIN, 0);
    lgGpioWrite(h_, config.MOTOR_IN2_PIN, 0);
    lgTxPwm(h_, config.MOTOR_ENABLE_PIN, 0, 0, 0, 0);
    try {
      pwm(channel_ + "enable", 0);
    } catch (const std::exception& error) {
      RCLCPP_ERROR(get_logger(), "%s", error.what());
    }
    lgGpiochipClose(h_);
  }

private:
  void setDrive(double s) {
    if (s == drive_) return;
    drive_ = s;
    checkGpio(lgGpioWrite(h_, config.MOTOR_IN1_PIN, s < 0), "Motor IN1");
    checkGpio(lgGpioWrite(h_, config.MOTOR_IN2_PIN, s > 0), "Motor IN2");
    checkGpio(lgTxPwm(h_, config.MOTOR_ENABLE_PIN, config.DRIVE_PWM_FREQUENCY_HZ,
      std::abs(s) * config.DRIVE_PWM_MAX_DUTY_PERCENT, 0, 0), "Motor PWM");
  }

  void setSteer(double deg) {
    if (deg == steer_) return;
    steer_ = deg;
    const double pulse_range = config.STEER_PWM_MAX_US - config.STEER_PWM_MIN_US;
    const long pulse_us = static_cast<long>(
      config.STEER_PWM_MIN_US + deg / config.STEER_PWM_ANGLE_RANGE_DEG * pulse_range);
    pwm(channel_ + "duty_cycle", pulse_us * 1000);
  }

  void onCmd(const TwistStamped& m) {
    last_ = now();
    double v = m.twist.linear.x;
    double steering_rate = m.twist.angular.z;
    if (v < 0) steering_rate = -steering_rate;
    double deg =
      steering_rate / config.TWIST_TURN_RATE_AT_FULL_LOCK * config.TWIST_MAX_STEERING_ANGLE_DEG;
    setDrive(std::clamp(v / config.MAX_SPEED, -1.0, 1.0));
    setSteer(center_.value() - std::clamp(deg, -config.MAX_TURN, config.MAX_TURN));
  }

  void watchdog() {
    if ((now() - last_).seconds() > config.WATCHDOG_TIMEOUT_SECONDS) setDrive(0);
  }

  SteeringCenter center_{"/var/lib/robot/steering-center"};
  rclcpp::Service<Trigger>::SharedPtr calibrate_;
  const std::string channel_ = "pwm" + std::to_string(config.STEER_PWM_CHANNEL) + "/";
  int h_;
  double drive_ = 0, steer_ = -9;
  rclcpp::Time last_{0, 0, RCL_ROS_TIME};
  rclcpp::Subscription<TwistStamped>::SharedPtr sub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  try {
    rclcpp::spin(std::make_shared<Driver>());
  } catch (const std::exception& error) {
    RCLCPP_FATAL(rclcpp::get_logger(config.NODE_NAME), "%s", error.what());
    rclcpp::shutdown();
    return 1;
  }
  rclcpp::shutdown();
}

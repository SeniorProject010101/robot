#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <lgpio.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <thread>
#include "../configuration/config.hpp"

using geometry_msgs::msg::TwistStamped;

void pwm(const std::string& file, long value) {
  std::ofstream(std::string(config.PWM_CHIP_PATH) + "/" + file) << value;
}

class Driver : public rclcpp::Node {
public:
  Driver() : Node(config.NODE_NAME) {
    h_ = lgGpiochipOpen(config.GPIO_CHIP);
    for (int pin : {config.MOTOR_IN1_PIN, config.MOTOR_IN2_PIN, config.MOTOR_ENABLE_PIN})
      lgGpioClaimOutput(h_, 0, pin, 0);

    pwm("export", config.STEER_PWM_CHANNEL);
    std::this_thread::sleep_for(std::chrono::milliseconds(config.STEER_PWM_STARTUP_DELAY_MS));
    const std::string pwm_channel = "pwm" + std::to_string(config.STEER_PWM_CHANNEL) + "/";
    pwm(pwm_channel + "period", config.STEER_PWM_PERIOD_NS);
    setSteer(config.CENTER);
    pwm(pwm_channel + "enable", 1);

    sub_ = create_subscription<TwistStamped>(config.CMD_VEL_TOPIC, config.CMD_VEL_QUEUE_DEPTH,
      [this](TwistStamped::SharedPtr m) { onCmd(*m); });
    timer_ = create_wall_timer(std::chrono::milliseconds(config.WATCHDOG_PERIOD_MS),
      [this] { watchdog(); });
    RCLCPP_INFO(get_logger(), "driver ready");
  }

  ~Driver() override {
    setDrive(0);
    pwm("pwm" + std::to_string(config.STEER_PWM_CHANNEL) + "/enable", 0);
    lgGpiochipClose(h_);
  }

private:
  void setDrive(double s) {
    if (s == drive_) return;
    drive_ = s;
    lgGpioWrite(h_, config.MOTOR_IN1_PIN, s < 0);
    lgGpioWrite(h_, config.MOTOR_IN2_PIN, s > 0);
    lgTxPwm(h_, config.MOTOR_ENABLE_PIN, config.DRIVE_PWM_FREQUENCY_HZ,
      std::abs(s) * config.DRIVE_PWM_MAX_DUTY_PERCENT, 0, 0);
  }

  void setSteer(double deg) {
    if (deg == steer_) return;
    steer_ = deg;
    const double pulse_range = config.STEER_PWM_MAX_US - config.STEER_PWM_MIN_US;
    const long pulse_us = static_cast<long>(
      config.STEER_PWM_MIN_US + deg / config.STEER_PWM_ANGLE_RANGE_DEG * pulse_range);
    const std::string duty_cycle =
      "pwm" + std::to_string(config.STEER_PWM_CHANNEL) + "/duty_cycle";
    pwm(duty_cycle, pulse_us * 1000);
  }

  void onCmd(const TwistStamped& m) {
    last_ = now();
    double v = m.twist.linear.x;
    double steering_rate = m.twist.angular.z;
    if (v < 0) steering_rate = -steering_rate;
    double deg =
      steering_rate / config.TWIST_TURN_RATE_AT_FULL_LOCK * config.TWIST_MAX_STEERING_ANGLE_DEG;
    setDrive(std::clamp(v / config.MAX_SPEED, -1.0, 1.0));
    setSteer(config.CENTER - std::clamp(deg, -config.MAX_TURN, config.MAX_TURN));
  }

  void watchdog() {
    if ((now() - last_).seconds() > config.WATCHDOG_TIMEOUT_SECONDS) setDrive(0);
  }

  int h_;
  double drive_ = -9, steer_ = -9;
  rclcpp::Time last_{0, 0, RCL_ROS_TIME};
  rclcpp::Subscription<TwistStamped>::SharedPtr sub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Driver>());
  rclcpp::shutdown();
}
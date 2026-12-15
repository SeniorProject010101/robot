#pragma once
/**
 * @brief Central configuration for vehicle control.
 *
 * Contains ROS communication settings, hardware parameters,
 * PWM configuration, movement limits and watchdog settings.
 */
struct Config {
  const char* NODE_NAME;
  const char* PWM_CHIP_PATH;
  const char* CMD_VEL_TOPIC;
  int CMD_VEL_QUEUE_DEPTH;

  int GPIO_CHIP;
  int MOTOR_IN1_PIN;
  int MOTOR_IN2_PIN;
  int MOTOR_ENABLE_PIN;

  int STEER_PWM_CHANNEL;
  long STEER_PWM_PERIOD_NS;
  int STEER_PWM_STARTUP_DELAY_MS;
  int STEER_PWM_MIN_US;
  int STEER_PWM_MAX_US;
  double STEER_PWM_ANGLE_RANGE_DEG;

  int DRIVE_PWM_FREQUENCY_HZ;
  double DRIVE_PWM_MAX_DUTY_PERCENT;

  int WATCHDOG_PERIOD_MS;
  double WATCHDOG_TIMEOUT_SECONDS;

  double CENTER; ///< Default steering center in degrees.
  double MAX_TURN; ///< Maximum steering offset in degrees.
  double WHEELBASE;
  double MAX_SPEED;
  double REF_V;
  double MIN_SPEED_FOR_STEERING;

  double TWIST_MAX_STEERING_ANGLE_DEG;
  double TWIST_TURN_RATE_AT_FULL_LOCK;
};

extern const Config config;

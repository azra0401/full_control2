#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

using std::placeholders::_1;

class FullControl : public rclcpp::Node
{
public:
  FullControl() : Node("full_control_node")
  {
    scan_sub_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
      "/scan", 10, std::bind(&FullControl::scanCallback, this, _1));

    image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
      "/camera/color/image_raw", 10, std::bind(&FullControl::imageCallback, this, _1));

    cmd_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

    RCLCPP_INFO(this->get_logger(), "Full Control Node baslatildi");
  }

private:
  bool obstacle_detected_ = false;
  bool red_detected_ = false;

  void scanCallback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
  {
    float min_dist = *std::min_element(msg->ranges.begin(), msg->ranges.end());

    if (min_dist < 0.7) {
      obstacle_detected_ = true;
      RCLCPP_WARN(this->get_logger(), "Engel algilandi!");
    } else {
      obstacle_detected_ = false;
    }
    controlRobot();
  }

  void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
  {
    cv::Mat img = cv_bridge::toCvCopy(msg, "bgr8")->image;
    cv::Mat hsv, mask;

    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);
    cv::inRange(hsv, cv::Scalar(0,120,70), cv::Scalar(10,255,255), mask);

    red_detected_ = cv::countNonZero(mask) > 500;

    if (red_detected_)
      RCLCPP_INFO(this->get_logger(), "Kirmizi balon algilandi");

    controlRobot();
  }

  void controlRobot()
  {
    geometry_msgs::msg::Twist cmd;

    if (obstacle_detected_) {
      cmd.angular.z = 0.6;
      RCLCPP_INFO(this->get_logger(), "Engelden kaciniliyor");
    }
    else if (red_detected_) {
      cmd.linear.x = 0.3;
      RCLCPP_INFO(this->get_logger(), "Balon takip ediliyor");
    }
    else {
      cmd.linear.x = 0.4;
      RCLCPP_INFO(this->get_logger(), "Yol acik, ileri gidiliyor");
    }

    cmd_pub_->publish(cmd);
  }

  rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr scan_sub_;
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_pub_;
};

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<FullControl>());
  rclcpp::shutdown();
  return 0;
}

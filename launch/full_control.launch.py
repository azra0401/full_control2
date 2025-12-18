from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([

        Node(
            package='rplidar_ros',
            executable='rplidar_composition',
            parameters=[{'serial_baudrate': 256000}],
            output='screen'
        ),

        Node(
            package='realsense2_camera',
            executable='realsense2_camera_node',
            output='screen'
        ),

        Node(
            package='full_control',
            executable='full_control_node',
            output='screen'
        )
    ])

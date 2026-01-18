/*
 * Cleaning System Gazebo Plugin
 * Simple on/off control for spray nozzle and suction system
 * 
 * Services:
 *   /cleaning_system/spray (std_srvs/SetBool)
 *   /cleaning_system/suction (std_srvs/SetBool)
 * 
 * Topics (status):
 *   /cleaning_system/spray_status (std_msgs/Bool)
 *   /cleaning_system/suction_status (std_msgs/Bool)
 */

#include <gazebo/gazebo.hh>
#include <gazebo/physics/physics.hh>
#include <gazebo_ros/node.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_srvs/srv/set_bool.hpp>
#include <std_msgs/msg/bool.hpp>

namespace gazebo
{
  class CleaningSystemPlugin : public ModelPlugin
  {
  public:
    CleaningSystemPlugin() : ModelPlugin()
    {
    }

    virtual ~CleaningSystemPlugin()
    {
    }

    void Load(physics::ModelPtr _model, sdf::ElementPtr _sdf)
    {
      // Store the model pointer
      this->model = _model;
      
      // Initialize ROS node
      this->ros_node_ = gazebo_ros::Node::Get(_sdf);
      
      RCLCPP_INFO(this->ros_node_->get_logger(), 
                  "Cleaning System Plugin loaded for model: %s", 
                  this->model->GetName().c_str());
      
      // Create services
      this->spray_service_ = this->ros_node_->create_service<std_srvs::srv::SetBool>(
        "cleaning_system/spray",
        std::bind(&CleaningSystemPlugin::SprayServiceCallback, this,
                  std::placeholders::_1, std::placeholders::_2));
      
      this->suction_service_ = this->ros_node_->create_service<std_srvs::srv::SetBool>(
        "cleaning_system/suction",
        std::bind(&CleaningSystemPlugin::SuctionServiceCallback, this,
                  std::placeholders::_1, std::placeholders::_2));
      
      // Create status publishers
      this->spray_status_pub_ = this->ros_node_->create_publisher<std_msgs::msg::Bool>(
        "cleaning_system/spray_status", 10);
      
      this->suction_status_pub_ = this->ros_node_->create_publisher<std_msgs::msg::Bool>(
        "cleaning_system/suction_status", 10);
      
      // Initialize states
      this->spray_active_ = false;
      this->suction_active_ = false;
      
      // Connect to world update event
      this->update_connection_ = event::Events::ConnectWorldUpdateBegin(
        std::bind(&CleaningSystemPlugin::OnUpdate, this));
      
      RCLCPP_INFO(this->ros_node_->get_logger(), 
                  "Cleaning system services ready:");
      RCLCPP_INFO(this->ros_node_->get_logger(), 
                  "  - /cleaning_system/spray");
      RCLCPP_INFO(this->ros_node_->get_logger(), 
                  "  - /cleaning_system/suction");
    }

  private:
    void SprayServiceCallback(
      const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
      std::shared_ptr<std_srvs::srv::SetBool::Response> response)
    {
      this->spray_active_ = request->data;
      response->success = true;
      response->message = request->data ? "Spray activated" : "Spray deactivated";
      
      RCLCPP_INFO(this->ros_node_->get_logger(), 
                  "Spray %s", request->data ? "ON" : "OFF");
    }
    
    void SuctionServiceCallback(
      const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
      std::shared_ptr<std_srvs::srv::SetBool::Response> response)
    {
      this->suction_active_ = request->data;
      response->success = true;
      response->message = request->data ? "Suction activated" : "Suction deactivated";
      
      RCLCPP_INFO(this->ros_node_->get_logger(), 
                  "Suction %s", request->data ? "ON" : "OFF");
    }
    
    void OnUpdate()
    {
      // Publish status at 10Hz
      static int counter = 0;
      if (++counter >= 100) // Assuming ~1000Hz update rate
      {
        counter = 0;
        
        std_msgs::msg::Bool spray_msg;
        spray_msg.data = this->spray_active_;
        this->spray_status_pub_->publish(spray_msg);
        
        std_msgs::msg::Bool suction_msg;
        suction_msg.data = this->suction_active_;
        this->suction_status_pub_->publish(suction_msg);
      }
      
      // Here you could add visual effects or physics interactions
      // For now, we just track the state
      if (this->spray_active_)
      {
        // TODO: Add particle effects or force application for spray
      }
      
      if (this->suction_active_)
      {
        // TODO: Add suction force to nearby objects
      }
    }

    // Pointer to the model
    physics::ModelPtr model;
    
    // ROS node
    gazebo_ros::Node::SharedPtr ros_node_;
    
    // Services
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr spray_service_;
    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr suction_service_;
    
    // Publishers
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr spray_status_pub_;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr suction_status_pub_;
    
    // State
    bool spray_active_;
    bool suction_active_;
    
    // Gazebo event connection
    event::ConnectionPtr update_connection_;
  };

  // Register this plugin with the simulator
  GZ_REGISTER_MODEL_PLUGIN(CleaningSystemPlugin)
}

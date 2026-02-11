#include "ros/ros.h"
#include "geometry_msgs/PoseStamped.h"
#include "trajectory_gen/trajectory_generator.hpp"
#include "trajectory_gen/velocity_profile.hpp"
#include "franka_msgs/FrankaState.h"
#include <franka_msgs/SetForceTorqueCollisionBehavior.h>


#include <actionlib/client/simple_action_client.h>
#include <actionlib/client/terminal_state.h>
#include "franka_gripper/GraspAction.h"

#include "franka_msgs/SetLoad.h"

void FrankaStateCallback(const franka_msgs::FrankaState::ConstPtr& msg)
{
    // msg->O_T_EE //pose end effector
    // msg->O_F_ext_hat_K //force acting on the end effector
}

int main(int argc, char **argv)
{
    /**
     * The ros::init() function needs to see argc and argv so that it can perform
     * any ROS arguments and name remapping that were provided at the command line.
     * For programmatic remappings you can use a different version of init() which takes
     * remappings directly, but for most command-line programs, passing argc and argv is
     * the easiest way to do it.  The third argument to init() is the name of the node.
     *
     * You must call one of the versions of ros::init() before using any other
     * part of the ROS system.
     */
    ros::init(argc, argv, "trajectory_gen");
    /**
     * NodeHandle is the main access point to communications with the ROS system.
     * The first NodeHandle constructed will fully initialize this node, and the last
     * NodeHandle destructed will close down the node.
     */
    ros::NodeHandle n;

    /**
     * The advertise() function is how you tell ROS that you want to
     * publish on a given topic name. This invokes a call to the ROS
     * master node, which keeps a registry of who is publishing and who
     * is subscribing. After this advertise() call is made, the master
     * node will notify anyone who is trying to subscribe to this topic name,
     * and they will in turn negotiate a peer-to-peer connection with this
     * node.  advertise() returns a Publisher object which allows you to
     * publish messages on that topic through a call to publish().  Once
     * all copies of the returned Publisher object are destroyed, the topic
     * will be automatically unadvertised.
     *
     * The second parameter to advertise() is the size of the message queue
     * used for publishing messages.  If messages are published more quickly
     * than we can send them, the number here specifies how many messages to
     * buffer up before throwing some away.
     */
    
    

    franka_msgs::SetForceTorqueCollisionBehavior srv_coll_thr;
    srv_coll_thr.request.lower_force_thresholds_nominal = {100, 100, 100, 30, 30, 30};
    srv_coll_thr.request.upper_force_thresholds_nominal = {100, 100, 100, 30, 30, 30};
    srv_coll_thr.request.lower_torque_thresholds_nominal = {100, 100, 100, 80, 80, 40, 40};
    srv_coll_thr.request.upper_torque_thresholds_nominal = {100, 100, 100, 80, 80, 40, 40};
    
    if (!ros::service::waitForService("/franka_control/set_force_torque_collision_behavior", ros::Duration(5.0))) {
        ROS_ERROR("[Trajectory generator]: /franka_control/set_force_torque_collision_behavior.");
        return false;
    }
    if (!ros::service::call("/franka_control/set_force_torque_collision_behavior", srv_coll_thr) || !srv_coll_thr.response.success) {
        ROS_ERROR("[Trajectory generator]:: Could not set collision thresholds. Error: %s.",
            srv_coll_thr.response.error.c_str());
        return false;
    }


    
    
    ros::Publisher trajectory_pub = n.advertise<geometry_msgs::PoseStamped>("/cartesian_impedance_example_controller/equilibrium_pose", 1000);
    
    //*** START close gripper section
    actionlib::SimpleActionClient<franka_gripper::GraspAction> ac("franka_gripper/grasp", true); //to close the gripper (only necessary on the real robot)
    ROS_INFO("Waiting for action server to start.");
    // wait for the action server to start
    ac.waitForServer(); //will wait for infinite time
    ROS_INFO("Action server started, sending goal.");
    // send a goal to the action
    franka_gripper::GraspGoal goal;
    goal.width = 0.0;
    goal.speed = 0.02;
    ac.sendGoal(goal);
    //wait for the action to return
    bool finished_before_timeout = ac.waitForResult(ros::Duration(30.0));
    if (finished_before_timeout)
    {
        actionlib::SimpleClientGoalState state = ac.getState();
        ROS_INFO("Action finished: %s",state.toString().c_str());
    }
    else
    {
        ROS_INFO("Action did not finish before the time out.");
        ac.cancelGoal();
        throw std::runtime_error("Gripper action service not available");
    }
    //*** END close gripper section

    //*** START set load section
    ros::ServiceClient client = n.serviceClient<franka_msgs::SetLoad>("/franka_control/set_load");
    franka_msgs::SetLoad srv;
    srv.request.mass = 0.06;//60 g
    srv.request.F_x_center_load[0] = 0;
    srv.request.F_x_center_load[1] = 0;
    srv.request.F_x_center_load[2] = 4.5; //9cm long
    srv.request.load_inertia[0] = 6.45e-05;
    srv.request.load_inertia[4] = 6.45e-05;
    srv.request.load_inertia[8] = 4.8e-05; 
    client.call(srv);
    if (client.call(srv))
    {
        ROS_INFO("Load set successfully");
    }
    else
    {
        ROS_ERROR("Failed to set the load");
        return 1;
    }
    //*** END set load section

    ros::Subscriber sub = n.subscribe("/franka_state_controller/franka_states", 5, FrankaStateCallback);
    double rate = 1000;
    ros::Rate loop_rate(rate);
    /**
     * This is a message object. You stuff it with data, and then publish it.
     */
    geometry_msgs::PoseStamped msg;
    int seq = 0;


    ROS_INFO("Starting trajectory generation");
    double time = 0.0;
    while (ros::ok())
    {
        time = time + 1 / rate;
        seq += 1;
        // msg.pose.position.x = ;
        // msg.pose.position.y = ;
        // msg.pose.position.z = ; 
        msg.header.seq = seq;
        msg.header.frame_id = "panda_link0";
        
        /**
         * The publish() function is how you send messages. The parameter
         * is the message object. The type of this object must agree with the type
         * given as a template parameter to the advertise<>() call, as was done
         * in the constructor above.
         */
        // trajectory_pub.publish(msg);

        ros::spinOnce();
        loop_rate.sleep();
    }

    return 0;
}
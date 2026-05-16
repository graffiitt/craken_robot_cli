#ifndef __MAIN_H_
#define __MAIN_H_

#include "basecommand.h"
#include "planner.h"
#include "robot.h"
#include <condition_variable>

class JointMove : public BaseCommand {
public:
  JointMove(Service::Robot *robot) : robot_(robot) {}
  virtual CommandData::CMD_TYPE_t getType() const override {
    return CommandData::CMD_TYPE_t::JOINT;
  }

  virtual bool execute(const QJsonObject &data,
                       const std::vector<CommandData> &prg,
                       int &currNumCmd) override {
    qDebug() << "Executing JointMove" << __PRETTY_FUNCTION__ << data
             << currNumCmd;

    auto state = robot_->getStatus();
    if (!state.isConnected) {
      qDebug() << "Robot is not connected";
      return false;
    }

    Service::Robot::JointPose_t pose;
    robot_->moveToPose(pose);
    while (robot_->getStatus().isMoving) {
      std::unique_lock<std::mutex> lock(mutex_);
      cv_.wait_for(lock, std::chrono::milliseconds(100));
    }
    return true; // Вернуть true, если команда выполнена успешно
  }

  virtual bool stop() override {
    qDebug() << "Stopping JointMove" << __PRETTY_FUNCTION__;
    cv_.notify_all();
    return robot_->stop();
  }

private:
  Service::Robot *robot_;
  std::condition_variable cv_;
  std::mutex mutex_;
};

#endif // __MAIN_H_
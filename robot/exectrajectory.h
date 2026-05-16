#ifndef EXECTRAJECTORY_H
#define EXECTRAJECTORY_H

#include "mcu_sender.h"
#include "planner.h"
#include <QObject>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>

class ExecTrajectory : public QObject {
  Q_OBJECT
public:
  ExecTrajectory(MCU_Sender *mcu, QObject *parent = nullptr)
      : QObject(parent), mcu(mcu) {}
  ~ExecTrajectory() { stop(); }

public slots:
  bool moveToPose(QList<double> pose) { // from cmd
    isStop = false;

    for (int i = 0; i < 4; i++)
      mcu->sendAcc(i, acc);
    // get current pose
    auto currentPose = mcu->getPose();
    // get trajectory
    auto path = Planner::getPlan(currentPose, pose, acc);

    while (true) {
      std::unique_lock<class std::mutex> lock(mutex);
      if (cv.wait_for(lock, std::chrono::milliseconds(100),
                      [this]() { return isStop; })) {
        std::cout << "Trajectory execution stopped" << std::endl;
        // send stop command
        mcu->sendStop();
        return false;
      }
      currentPose = mcu->getPose();
      for (int i = 0; i < 4; i++)
        sendPoint(i, path[i]);
    }

    std::cout << "Moving to pose finished" << std::endl;
    return true;
  }

  void sendPoint(int idAxis, QList<Point_t> &path) {}

  bool moveAxis(int axisId, double pos) { // from ui
    isStop = false;
    mcu->sendAcc(axisId, acc);
    mcu->moveAxis(axisId, static_cast<int8_t>(pos), speed);
    while (true) {
      std::unique_lock<class std::mutex> lock(mutex);
      if (cv.wait_for(lock, std::chrono::milliseconds(100),
                      [this]() { return isStop; })) {
        std::cout << "Axis movement stopped" << std::endl;
        // send stop command
        mcu->sendStop();
        return false;
      }
    }
    std::cout << "Moving axis finished" << std::endl;
    return true;
  }

  bool stop() {
    std::lock_guard<std::mutex> lock(mutex);
    std::cout << "Stopping trajectory execution" << std::endl;
    isStop = true;
    cv.notify_all();
    return true;
  }

  bool isMoving() {
    std::lock_guard<std::mutex> lock(mutex);
    return true;
  }

  void setParams(int acc, int speed) {
    std::lock_guard<std::mutex> lock(mutex);
    this->acc = acc;
    this->speed = speed;
  }

private:
  MCU_Sender *mcu;

  std::mutex mutex;
  std::condition_variable cv;
  bool isStop{false};

  int acc{0};
  int speed{0};
};

#endif // EXECTRAJECTORY_H
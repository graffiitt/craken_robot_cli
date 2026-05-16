#ifndef ROBOT_H
#define ROBOT_H

#include "exectrajectory.h"
#include "mcu_sender.h"
#include "planner.h"
#include <QThread>

namespace Service {
class Robot : public QObject {
  Q_OBJECT
public:
  struct Status_t {
    bool isConnected{false};
    bool isMoving{false};
  };
  
  struct JointPose_t {
    double j1;
    double j2;
    double j3;
    double j4;
  };

  Robot(QObject *parent = nullptr);
  ~Robot();

  // control
  bool moveToPose(const JointPose_t &pose);
  bool moveAxis(int axisId, double pos);
  bool stop();

  // getters
  Status_t getStatus() {
    Status_t s;
    s.isConnected = mcu->isConnected();
    s.isMoving = exec_->isMoving();
    return s;
  };

  QList<double> getPose();

  // setters
  void setParams(int acc, int speed);

private:
  QThread *thread_{nullptr};
  QThread *thread2_{nullptr};
  ExecTrajectory *exec_{nullptr};
  MCU_Sender *mcu;
};
}; // namespace Service

#endif // ROBOT_H
#include "robot.h"
#include "exectrajectory.h"
#include "mcu_sender.h"

using namespace Service;

Robot::Robot(QObject *parent) : QObject(parent) {

  thread_ = new QThread(this);
  mcu = new MCU_Sender();
  mcu->moveToThread(thread_);

  thread2_ = new QThread(this);
  exec_ = new ExecTrajectory(mcu);
  exec_->moveToThread(thread2_);

  thread_->start();
  thread2_->start();

  QMetaObject::invokeMethod(mcu, &MCU_Sender::init);
  connect(thread2_, &QThread::destroyed, exec_, &ExecTrajectory::deleteLater);
  connect(thread_, &QThread::destroyed, mcu, &MCU_Sender::deleteLater);
}

Robot::~Robot() { 
  thread_->quit();
  thread2_->quit();
 }

void Robot::setParams(int acc, int speed) {
  exec_->setParams(acc, speed);
}

bool Robot::moveToPose(const JointPose_t &pose) {
  QList<double> l;
  l << pose.j1 << pose.j2 << pose.j3 << pose.j4;
  QMetaObject::invokeMethod(exec_, "moveToPose", Qt::AutoConnection,
                            Q_ARG(QList<double>, l));
  return true;
}

bool Robot::moveAxis(int axisId, double pos) {
  QMetaObject::invokeMethod(exec_, "moveAxis", Qt::AutoConnection,
                            Q_ARG(int, axisId), Q_ARG(double, pos));
  return true;
}

bool Robot::stop() {
  exec_->stop();
  return true;
}

QList<double> Robot::getPose() {
  return mcu->getPose();
}

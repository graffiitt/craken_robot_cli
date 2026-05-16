#ifndef _MCU_SENDER_H_
#define _MCU_SENDER_H_

#include <QObject>
#include <QSerialPort>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <sys/types.h>

class MCU_Sender : public QObject {
  Q_OBJECT
public:
  MCU_Sender(QObject *parent = nullptr) : QObject(parent) {}

  struct __attribute__((packed)) State_t {
    uint8_t enable : 1;
    uint8_t mode : 3;
    uint8_t reserved : 4;
  };

  void init() {
    serialPort_ = new QSerialPort(this);
    serialPort_->setPortName("/dev/tty.usbmodem3368328D32371");
    if (serialPort_->open(QIODevice::ReadWrite)) {
      std::cout << "Serial port opened" << std::endl;
    }
    std::cout << "MCU sender init" << std::endl;
  }

  bool isConnected() {
    std::lock_guard<std::mutex> lock(mutex);
    if (!serialPort_)
      return false;
    return serialPort_->isOpen();
  }

  bool sendPoint(int idAxis, double pos, int speed) {
    std::cout << "Sending point to MCU: axis " << idAxis << ", pos " << pos
              << ", speed " << speed << std::endl;
    return true;
  }

  void moveAxis(int idAxis, int8_t dir, double speed) {
    std::cout << "Moving axis " << idAxis << " in direction " << (int)dir << " with speed " << speed
              << std::endl;
  }

  void sendAcc(int idAxis, double acc){
    std::cout << "Sending acc to MCU for axis " << idAxis << acc << std::endl;
  }

  void sendStop() {
    std::cout << "Sending stop to MCU" << std::endl;
    for (int i = 0; i < 4; i++)
      sendStop(i);
  }

  void sendStop(int idAxis) {
    std::cout << "Sending stop to MCU for axis " << idAxis << std::endl;
  }

  QList<double> getPose() { // angle status
    std::cout << "Getting data from MCU" << std::endl;
    return {};
  }

private:
  std::mutex mutex;
  QSerialPort *serialPort_{nullptr};
};

#endif
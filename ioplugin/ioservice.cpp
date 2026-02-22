#include "ioservice.h"

#include <QDebug>
#include <QModbusDataUnit>
#include <QModbusTcpClient>
#include <QTimer>
#include <QUrl>
#include "ioservice_pr.h"
#include <QThread>

IO_Service::IO_Service() {
  std::lock_guard<std::mutex> lock(mutex);

  auto thread = new QThread();
  d_ptr = new IO_Service_Private();
  d_ptr->moveToThread(thread);
  thread->start();

  // Setup modbus in the thread
   QMetaObject::invokeMethod(d_ptr, "setupModbus", Qt::QueuedConnection);
}

IO_Service::~IO_Service() { delete d_ptr; }

bool IO_Service::setState(int id, bool state) {
  std::lock_guard<std::mutex> lock(mutex);
  if (id < maxIdPort) {
    bool result;
    QMetaObject::invokeMethod(d_ptr, "writeState", Qt::BlockingQueuedConnection,
                              Q_RETURN_ARG(bool, result), Q_ARG(int, id),
                              Q_ARG(bool, state));
    return result;
    // return d_ptr->writeState(id, state);
  }
  return false;
}

bool IO_Service::getState(int id, bool &state) {
  std::lock_guard<std::mutex> lock(mutex);
  if (id < maxIdPort) {
    bool result;
    QMetaObject::invokeMethod(d_ptr, "readState", Qt::BlockingQueuedConnection,
                              Q_RETURN_ARG(bool, result), Q_ARG(int, id),
                              Q_ARG(bool &, state));
    return result;
    //    return d_ptr->readState(id, state);
  }
  return false;
}

bool IO_Service::getState(std::vector<bool> &states) {
  std::lock_guard<std::mutex> lock(mutex);
  bool result;
  QMetaObject::invokeMethod(d_ptr, "readState", Qt::BlockingQueuedConnection,
                            Q_RETURN_ARG(bool, result),
                            Q_ARG(std::vector<bool> &, states));
  return result;
  //   return d_ptr->readState(states);
}
bool IO_Service::isError() {
    std::lock_guard<std::mutex> lock(mutex);
    return d_ptr->isError();
}

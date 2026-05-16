#ifndef IOSERVICE_PR_H
#define IOSERVICE_PR_H

#include <QCoreApplication>
#include <QDebug>
#include <QModbusDataUnit>
#include <QModbusRtuSerialMaster>
#include <QObject>
#include <QString>
#include <QUrl>

class IO_Service_Private : public QObject {
  Q_OBJECT
private:
  QModbusClient *modbusClient = nullptr;
  static constexpr int mb_addr = 1;

public:
  explicit IO_Service_Private(QObject *parent = nullptr) : QObject(parent) {}

public slots:
  void setupModbus() {
    modbusClient = new QModbusRtuSerialMaster(this);
    modbusClient->setConnectionParameter(QModbusDevice::SerialPortNameParameter,
                                        "/dev/tty.usbmodem3368328D32371");
                                        // "/dev/ttyUSB0");
    // const auto url = QUrl::fromUserInput("192.168.31.144:50000");
    // modbusClient->setConnectionParameter(QModbusDevice::NetworkAddressParameter,
                                        //  url.host());
    // modbusClient->setConnectionParameter(QModbusDevice::NetworkPortParameter,
                                        //  url.port());
    modbusClient->setTimeout(100);
    modbusClient->setNumberOfRetries(2);

    connect(modbusClient, &QModbusClient::stateChanged, this,
            &IO_Service_Private::onModbusStateChanged);
    connect(modbusClient, &QModbusClient::errorOccurred, this,
            &IO_Service_Private::onModbusError);

    modbusClient->connectDevice();
  }

  bool writeState(int id, bool state) {
    if (modbusClient->state() != QModbusDevice::ConnectedState) {
      qDebug() << "Modbus client not connected";
      return false;
    }

    QModbusDataUnit unit = QModbusDataUnit(QModbusDataUnit::Coils, id, 1);
    unit.setValue(0, state);

    if (auto reply = modbusClient->sendWriteRequest(unit, mb_addr)) {
      if (!reply->isFinished()) {
        bool isFinished = false;
        bool result = true;
        connect(reply, &QModbusReply::finished, this,
                [this, reply, &isFinished, &result]() {
                  const auto error = reply->error();
                  if (error == QModbusDevice::ProtocolError) {
                    qDebug() << "Protocol error:"
                             << reply->rawResult().exceptionCode();
                    result = false;
                  } else if (error != QModbusDevice::NoError) {
                    qDebug() << "Write error:" << reply->errorString();
                    result = false;
                  }
                  isFinished = true;
                  reply->deleteLater();
                });
        // Wait for the write operation to finish
        while (!isFinished) {
          QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        }
        return result;
      } else {
        reply->deleteLater();
        qDebug() << "Error sending write request no connection";
        return false;
      }
    } else {
      qDebug() << "Error sending write request";
      return false;
    }
    return false;
  }

  bool readState(int id, bool &state) {
    if (modbusClient->state() != QModbusDevice::ConnectedState) {
      qDebug() << "Modbus client not connected";
      return false;
    }

    auto unit = QModbusDataUnit(QModbusDataUnit::Coils, id, 1);
    if (auto reply = modbusClient->sendReadRequest(unit, mb_addr)) {
      if (!reply->isFinished()) {
        bool isFinished = false;
        bool result = true;
        connect(reply, &QModbusReply::finished, this,
                [this, reply, &state, &isFinished, &result]() {
                  if (reply->error() == QModbusDevice::NoError) {
                    const auto result = reply->result();
                    state = result.value(0);
                  } else {
                    result = false;
                    qDebug() << "Read error:" << reply->errorString();
                  }
                  reply->deleteLater();
                  isFinished = true;
                });
        // wair for read to finish
        while (!isFinished) {
          QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        }
        return result;

      } else {
        reply->deleteLater();
        qDebug() << "Error sending read request";
        return false;
      }
    }
    return false;
  }

  bool readState(std::vector<bool> &states) {
    if (modbusClient->state() != QModbusDevice::ConnectedState) {
      qDebug() << "Modbus client not connected";
      return false;
    }

    auto unit = QModbusDataUnit(QModbusDataUnit::Coils, 0, 16);
    if (auto reply = modbusClient->sendReadRequest(unit, mb_addr)) {
      if (!reply->isFinished()) {
        bool isFinished = false;
        bool result = true;
        connect(reply, &QModbusReply::finished, this,
                [this, reply, &states, &isFinished, &result]() {
                  if (reply->error() == QModbusDevice::NoError) {
                    const auto result = reply->result();
                    states.resize(result.valueCount());
                    for (int i = 0; i < result.valueCount(); i++) {
                      states[i] = result.value(i);
                    }
                  } else {
                    result = false;
                    qDebug() << "Read error:" << reply->errorString();
                  }
                  reply->deleteLater();
                  isFinished = true;
                });
        // wair for read to finish
        while (!isFinished) {
          QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        }
        return result;

      } else {
        reply->deleteLater();
        qDebug() << "Error sending read request";
        return false;
      }
    }
    return false;
  }

  void onModbusStateChanged(QModbusDevice::State state) {
    if (state == QModbusDevice::ConnectedState) {
      qDebug() << "Modbus connected";
    } else if (state == QModbusDevice::UnconnectedState) {
      qDebug() << "Modbus disconnected";
    }
  }

  void onModbusError(QModbusDevice::Error error) {
    if (error == QModbusDevice::NoError)
      return;
    qWarning() << "Modbus error:" << modbusClient->errorString();
  }

  bool isError() { return modbusClient->error() != QModbusDevice::NoError; }
};

#endif // IOSERVICE_PR_H
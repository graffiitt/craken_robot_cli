#ifndef IOCMD_H
#define IOCMD_H

#include "basecommand.h"
#include "ioservice.h"

class IOCmd : public BaseCommand {
public:
  IOCmd(IO_Service *io_service) : io_service_(io_service) {}

  virtual CommandData::CMD_TYPE_t getType() const override {
    return CommandData::CMD_TYPE_t::IO;
  }

  virtual bool execute(const QJsonObject &data,
                       const std::vector<CommandData> &prg,
                       int &currNumCmd) override {

    qDebug() << "Executing IOCmd" << __PRETTY_FUNCTION__ << data << currNumCmd;
    bool state = static_cast<int>(data.value("state").toInt());
    int pinId = data.value("pinID").toInt();

    return io_service_->setState(pinId, state);
  }

private:
  IO_Service *io_service_{nullptr};
};

#endif // IOCMD_H
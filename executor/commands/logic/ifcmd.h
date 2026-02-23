#ifndef IFCMD_H
#define IFCMD_H

#include "basecommand.h"
#include "ioservice.h"

class IFCmd : public BaseCommand {

  enum ConditionName { NUM, REG, POSREG, IO };
  enum OperatorName { EQUAL, LESS, MORE };

public:
  IFCmd(IO_Service *io_service) : BaseCommand(), io_service_(io_service) {}

  virtual CommandData::CMD_TYPE_t getType() const override {
    return CommandData::CMD_TYPE_t::IF;
  }

  virtual bool execute(const QJsonObject &data,
                       const std::vector<CommandData> &prg,
                       int &currNumCmd) override {

    qDebug() << "Executing IFCmd" << __PRETTY_FUNCTION__ << data << currNumCmd;

    int it1;
    switch (data["cond1"].toObject()["cond"].toInt()) {
    case ConditionName::NUM:
      it1 = data["cond1"].toObject()["it1"].toInt();
      break;
    case ConditionName::REG:
      it1 = global_registers_->getRegister(
          data["cond1"].toObject()["it1"].toInt());
      break;
    case ConditionName::POSREG:
      it1 = global_pos_register_->getPositionRegister(
          data["cond1"].toObject()["it1"].toInt(),
          data["cond1"].toObject()["it2"].toInt());
      break;
    case ConditionName::IO: {
      bool state;
      if (!io_service_->getState(data["cond1"].toObject()["it1"].toInt(),
                                 state)) {
        qDebug() << "Error reading IO state in IFCmd";
        return false;
      }
      it1 = state;
      qDebug() << "IFCmd read IO state:" << it1 << state;
    } break;
    default:
      qDebug() << "Unknown condition type it1 in IFCmd";
      return false;
    }

    int it2;
    switch (data["cond2"].toObject()["cond"].toInt()) {
    case ConditionName::NUM:
      it2 = data["cond2"].toObject()["it1"].toInt();
      break;
    case ConditionName::REG:
      it2 = global_registers_->getRegister(
          data["cond2"].toObject()["it1"].toInt());
      break;
    case ConditionName::POSREG:
      it2 = global_pos_register_->getPositionRegister(
          data["cond2"].toObject()["it1"].toInt(),
          data["cond2"].toObject()["it2"].toInt());
      break;
    case ConditionName::IO: {
      bool state;
      if (!io_service_->getState(data["cond2"].toObject()["it1"].toInt(),
                                 state)) {
        qDebug() << "Error reading IO state in IFCmd";
        return false;
      }
      it2 = state;
    } break;
    default:
      qDebug() << "Unknown condition type it2 in IFCmd";
      return false;
    }

    // compare

    bool res = false;
    switch (data["operator"].toInt()) {
    case OperatorName::EQUAL:
      res = it1 == it2;
      break;
    case OperatorName::LESS:
      res = it1 < it2;
      break;
    case OperatorName::MORE:
      res = it1 > it2;
      break;
    default:
      qDebug() << "Unknown operator type in IFCmd";
      return false;
    }

    if (res) { // переход по условию
      int targetLabelId = data.value("goto").toInt();
      // Поиск команды с указанной меткой
      for (size_t i = 0; i < prg.size(); ++i) {
        if (prg[i].typeCmd == CommandData::CMD_TYPE_t::LABEL &&
            prg[i].data["num"].toInt() == targetLabelId) {
          currNumCmd = static_cast<int>(i);
          return true;
        }
      }
      qDebug() << "Label with ID" << targetLabelId << "not found.";
      return false;
    }
    return true;
  }

private:
  IO_Service *io_service_{nullptr};
};

#endif
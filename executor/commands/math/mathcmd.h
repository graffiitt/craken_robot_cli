#ifndef MATHCMD_H
#define MATHCMD_H

#include "basecommand.h"

class MathCmd : public BaseCommand {
public:
  virtual CommandData::CMD_TYPE_t getType() const override {
    return CommandData::CMD_TYPE_t::MATH;
  }

  virtual bool execute(const QJsonObject &data,
                       const std::vector<CommandData> &prg,
                       int &currNumCmd) override {
    qDebug() << "Executing MathCmd" << __PRETTY_FUNCTION__ << data
             << currNumCmd;

    int it1;
    switch (data["cond1"].toInt()) {
    case 0: // NUM
      it1 = data["cond1_item_1"].toInt();
      break;
    case 1: // REG
      it1 = global_registers_->getRegister(data["cond1_item_1"].toInt());
      break;
    case 2: // POSREG
      it1 = global_pos_register_->getPositionRegister(
          data["cond1_item_1"].toInt(), data["cond1_item_2"].toInt());
      break;
    }

    int it2;
    switch (data["cond2"].toInt()) {
    case 0: // NUM
      it2 = data["cond2_item_1"].toInt();
      break;
    case 1: // REG
      it2 = global_registers_->getRegister(data["cond2_item_1"].toInt());
      break;
    case 2: // POSREG
      it2 = global_pos_register_->getPositionRegister(
          data["cond2_item_1"].toInt(), data["cond2_item_2"].toInt());
      break;
    }

    int result;
    switch (data["operator"].toInt()) {
    case 0: // +
      result = it1 + it2;
      break;
    case 1: // -
      result = it1 - it2;
      break;
    case 2: // *
      result = it1 * it2;
      break;
    case 3: // /
      if (it2 == 0) {
        qDebug() << "Division by zero in MathCmd";
        return false;
      }
      result = it1 / it2;
      break;
    default:
      qDebug() << "Unknown operator type in MathCmd";
      return false;
    }

    // Сохранение результата
    bool res = false;
    switch (data["cond_out"].toInt()) {
    case 0: // REG
      res = global_registers_->setRegister(data["cond_out_item_1"].toInt(), result);
      break;
    case 1: // POSREG
      res = global_pos_register_->setPositionRegister(data["cond_out_item_1"].toInt(),
                                                      data["cond_out_item_2"].toInt(),
                                                      result);
      break;
    default:
      qDebug() << "Unknown output type in MathCmd";
      return false;
    }
    if (!res) {
      qDebug() << "Failed to save result in MathCmd" << result;
    }
    return res;
  }
};

#endif // MATHCMD_H
#ifndef GOTOCMD_H
#define GOTOCMD_H

#include "basecommand.h"

class GotoCmd : public BaseCommand {
public:
  CommandData::CMD_TYPE_t getType() const override {
    return CommandData::CMD_TYPE_t::GOTO;
  }
  bool execute(const QJsonObject &data, const std::vector<CommandData> &prg,
               int &currNumCmd) override {
    qDebug() << "Executing GotoCmd" << __PRETTY_FUNCTION__ << data
             << currNumCmd;
    int targetLabelId = data.value("num").toInt();

    // Поиск команды с указанным меткой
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
};

#endif // GOTOCMD_H
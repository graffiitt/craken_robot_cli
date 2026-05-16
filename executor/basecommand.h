#ifndef BASECOMMAND_H
#define BASECOMMAND_H

#include "registers.h"
#include <QJsonObject>
#include <QString>
#include <vector>

#include <QDebug>
///
/// \brief The CommandData class - структура для хранения данных команды
///
class CommandData {
public:
  enum CMD_TYPE_t {
    LIN = 0x01,
    JOINT = 0x02,
    LABEL = 0x03, // yes
    MSG = 0x04,   // yes
    IO = 0x05,    // yes
    GOTO = 0x06,  // yes
    WAIT = 0x07,  // yes
    IF = 0x08,    // yes
    MATH = 0x09,  // yes
  };

  int id;         // уникальный id команды
  int id_next{0}; // id следующей команды
  QJsonObject data;
  int typeCmd{0}; // CMD_TYPE_t
};

class BaseCommand {
public:
  virtual ~BaseCommand() = default;
  virtual CommandData::CMD_TYPE_t getType() const = 0;

  void setGlobalRegisters(Register *global_registers,
                          PositionRegister *global_pos_register) {
    global_registers_ = global_registers;
    global_pos_register_ = global_pos_register;
  }

  virtual bool stop() {return true;}
  virtual bool execute(const QJsonObject &data,
                       const std::vector<CommandData> &prg,
                       int &currNumCmd) = 0;

protected:
  Register *global_registers_{nullptr};
  PositionRegister *global_pos_register_{nullptr};
};

#endif // COMMANDDATA_H

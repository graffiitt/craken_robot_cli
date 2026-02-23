#include "executor.h"
#include <QJsonDocument>
#include <chrono>
#include <iostream>

#include "commands/io/iocmd.h"
#include "commands/logic/gotocmd.h"
#include "commands/logic/waitcmd.h"
#include "commands/logic/ifcmd.h"
#include "commands/math/mathcmd.h"
#include "emptycmd.h"

ExecutorPrg::ExecutorPrg(IO_Service *io_service): io_service_(io_service) {

  dbWorker.connect("192.168.31.179", 5434, "craken_db", "vlad", "111222");
  exec_thread_ = std::thread(&ExecutorPrg::run, this);

  // Регистрируем команды
  auto cmd_msg = new EmptyCmd(CommandData::CMD_TYPE_t::MSG);
  registerCmd(cmd_msg);

  auto cmd_label = new EmptyCmd(CommandData::CMD_TYPE_t::LABEL);
  registerCmd(cmd_label);

  auto cmd_io = new IOCmd(io_service);
  registerCmd(cmd_io);

  auto cmd_goto = new GotoCmd();
  registerCmd(cmd_goto);

  auto cmd_wait = new WaitCmd();
  registerCmd(cmd_wait);

  auto cmd_if = new IFCmd(io_service);
  registerCmd(cmd_if);

  auto cmd_math = new MathCmd();
  registerCmd(cmd_math);
}

ExecutorPrg::~ExecutorPrg() {
  std::lock_guard<std::mutex> lock(mutex_run_);
  stop_thread_ = true;
  cv_.notify_one();
  if (exec_thread_.joinable()) {
    exec_thread_.join();
  }

  for (auto &cmd : registered_cmds_) {
    delete cmd.second;
  }
};

bool ExecutorPrg::loadProgramm(int idPrg) {
  std::unique_lock<std::mutex> lock(mutex_);

  program_.clear();
  exec_state_.currentCmdNum = 0;

  auto sql = QString("SELECT id, next_id, data, type FROM programmd WHERE "
                     "sv_programm='%1';")
                 .arg(idPrg);
  auto query = dbWorker.executeQuery(sql);
  if (query == nullptr) {
    exec_state_.lastError = dbWorker.getLastError().toStdString();
    return false;
  }
  std::vector<CommandData> buff;
  for (int i = 0; i < PQntuples(query); i++) {
    CommandData cmd;
    cmd.id = std::atoi(PQgetvalue(query, i, 0));
    cmd.id_next = std::atoi(PQgetvalue(query, i, 1));
    cmd.typeCmd = std::atoi(PQgetvalue(query, i, 3));
    cmd.data = QJsonDocument::fromJson(PQgetvalue(query, i, 2)).object();
    buff.push_back(cmd);
  }
  PQclear(query);

  std::function<void(int)> appendCmd = [&](int next_id) {
    for (const auto &cmd : buff) {
      if (cmd.id_next == next_id) {
        appendCmd(cmd.id);
        std::cout << "Loaded command ID " << cmd.id << ": " << cmd.data["text"].toString().toStdString()
                  << std::endl;
        program_.push_back(cmd);
      }
    }
  };
  appendCmd(0);

  return true;
}

void ExecutorPrg::runProgramm() {
  std::lock_guard<std::mutex> lock(mutex_);
  exec_state_.lastError.clear();
  exec_state_.isHold = false;
  exec_state_.isRunning = true;
  if (program_.empty()) {
    exec_state_.lastError = "No program loaded";
    exec_state_.isRunning = false;
  }
}

void ExecutorPrg::stopProgramm() {
  std::lock_guard<std::mutex> lock(mutex_);
  exec_state_.lastError.clear();
  exec_state_.isRunning = false;
  exec_state_.isHold = true;
  // TODO: send stop to robot
  auto cmd_type = program_[exec_state_.currentCmdNum].typeCmd;
  auto it =
      registered_cmds_.find(static_cast<CommandData::CMD_TYPE_t>(cmd_type));
  if (it != registered_cmds_.end()) {
    it->second->stop();
  }
}

void ExecutorPrg::changeModeExec() {
  std::lock_guard<std::mutex> lock(mutex_);
  exec_state_.lastError.clear();
  exec_state_.isStep = !exec_state_.isStep;
}

void ExecutorPrg::run() {
  while (true) {
    std::unique_lock<std::mutex> lock(mutex_run_);
    if (cv_.wait_for(lock, std::chrono::milliseconds(150),
                     [this]() { return stop_thread_; })) {
      std::cout << "Executor thread stopping" << std::endl;
      break;
    }
    mutex_.lock();
    // Выполнение программы
    if (!exec_state_.isRunning) {
      mutex_.unlock();
      continue;
    }

    if (exec_state_.isStep)
      exec_state_.isRunning = false;

    if (!executeCurrentCmd()) {
      exec_state_.isRunning = false;
      exec_state_.lastError = "Error executing command number " +
                              std::to_string(exec_state_.currentCmdNum);
      mutex_.unlock();
      continue;
    }

    exec_state_.currentCmdNum++;
    if (exec_state_.currentCmdNum >= program_.size()) {
      exec_state_.isRunning = false;
      exec_state_.currentCmdNum = 0;
      exec_state_.lastError = "Program execution completed";
    }
    mutex_.unlock();
  }
}

void ExecutorPrg::registerCmd(BaseCommand *cmd) {
  if (registered_cmds_.find(cmd->getType()) != registered_cmds_.end()) {
    std::cout << "Command type already registered: " << cmd->getType()
              << std::endl;
    return;
  }
  registered_cmds_[cmd->getType()] = cmd;
  // Передаем глобальные регистры команде
  cmd->setGlobalRegisters(&gl_registers_, &gl_position_register_);
}

bool ExecutorPrg::executeCurrentCmd() {
  if (exec_state_.currentCmdNum >= program_.size()) {
    exec_state_.lastError = "Current command number out of range";
    return false;
  }
  // Выполнение текущей команды
  std::cout << "Executing command ID " << program_[exec_state_.currentCmdNum].id
            << std::endl;

  auto cmd_type = program_[exec_state_.currentCmdNum].typeCmd;
  auto it =
      registered_cmds_.find(static_cast<CommandData::CMD_TYPE_t>(cmd_type));
  if (it == registered_cmds_.end()) {
    exec_state_.lastError = "Unknown command type: " + std::to_string(cmd_type);
    std::cout << exec_state_.lastError << std::endl;
    return false;
  }

  int numberCmd = exec_state_.currentCmdNum;
  mutex_.unlock();
  bool result = it->second->execute(program_[exec_state_.currentCmdNum].data,
                                    program_, numberCmd);
  mutex_.lock();
  if (result)
    exec_state_.currentCmdNum = numberCmd;

  return result;
}

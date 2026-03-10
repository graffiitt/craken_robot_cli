#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "DBWorker.h"
#include "basecommand.h"
#include "registers.h"
#include <mutex>
#include <thread>
#include <vector>
#include "ioservice.h"

class ExecutorPrg final {
public:
  enum ModeExecution {
    AUTO,
    STEP,
    STOP,
  };

  class ExecState {
  public:
    bool stateIO{false};
    bool isHold{false};
    bool isStep{false};
    bool isRunning{false};
    int currentCmdNum{0};
    std::string lastError;
  };

  ExecutorPrg(IO_Service *io_service);
  ~ExecutorPrg();

  bool loadProgramm(int idPrg);
  void runProgramm();
  void stopProgramm();
  void changeModeExec();
  const ExecState &getExecState() {
    std::lock_guard<std::mutex> lock(mutex_);
    exec_state_.stateIO = io_service_->isError();
    return exec_state_;
  }

  Register *getGlobalRegisters() { return &gl_registers_; }
  PositionRegister *getGlobalPositionRegister() { return &gl_position_register_; }

private:
  void run();
  void registerCmd(BaseCommand *cmd);
  bool executeCurrentCmd();

  std::mutex mutex_;
  std::mutex mutex_run_;
  std::thread exec_thread_;
  std::condition_variable cv_;
  bool stop_thread_{false};

  ExecState exec_state_;
  Register gl_registers_;
  PositionRegister gl_position_register_;

  std::vector<CommandData> program_;
  
  std::map<CommandData::CMD_TYPE_t, BaseCommand*> registered_cmds_;

  DBWorker dbWorker;
  IO_Service *io_service_{nullptr};
};

#endif
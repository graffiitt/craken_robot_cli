#ifndef WAITCMD_H
#define WAITCMD_H

#include "basecommand.h"
#include <mutex>

class WaitCmd : public BaseCommand {
public:
  CommandData::CMD_TYPE_t getType() const override {
    return CommandData::CMD_TYPE_t::WAIT;
  }

  bool stop() override {
    qDebug() << "Stopping WaitCmd" << __PRETTY_FUNCTION__;
    std::lock_guard<std::mutex> lock(mutex_);
    stop_requested_ = true;
    cv_.notify_all(); // Разблокируем выполнение, если оно ожидает
    return true;
  }

  bool execute(const QJsonObject &data, const std::vector<CommandData> &prg,
               int &currNumCmd) override {
                
    qDebug() << "Executing WaitCmd" << __PRETTY_FUNCTION__ << data
             << currNumCmd;
    stop_requested_ = false;
    int waitTimeMs = data.value("time").toInt();
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait_for(lock, std::chrono::milliseconds(waitTimeMs));

    return !stop_requested_;
  }

private:
  std::mutex mutex_;
  std::condition_variable cv_;
  bool stop_requested_ = false;
};

#endif // WAITCMD_H
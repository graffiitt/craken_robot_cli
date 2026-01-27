#ifndef IOSERVICE
#define IOSERVICE

#include <mutex>
#include <vector>

class IO_Service {
public:
  explicit IO_Service() {

    std::lock_guard<std::mutex> lock(mutex);
    for (int i = 0; i < 16; ++i) {
      io_states_.push_back(false);
    }
  }

  bool setState(int id, bool state) {
    std::lock_guard<std::mutex> lock(mutex);
    if (id < io_states_.size()) {
      io_states_[id] = state;
      return true;
    }
    return false;
  }

  bool getState(int id, bool &state) {
    std::lock_guard<std::mutex> lock(mutex);

    if (id > io_states_.size())
      return false;
    return io_states_[id];
  }

  bool getState(std::vector<bool> &states) {
    std::lock_guard<std::mutex> lock(mutex);
    states = io_states_;
    return true;
  }

private:
  std::vector<bool> io_states_;
  std::mutex mutex;
};

#endif
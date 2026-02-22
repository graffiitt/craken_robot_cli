#ifndef IOSERVICE
#define IOSERVICE

#include <QObject>
#include <mutex>
#include <vector>

class IO_Service_Private;

class IO_Service : public QObject {
  Q_OBJECT

public:
  explicit IO_Service();
  ~IO_Service();

  bool setState(int id, bool state);
  bool getState(int id, bool &state);
  bool getState(std::vector<bool> &states);

  bool isError();

  // bool setState(int id, bool state) {
  //   std::lock_guard<std::mutex> lock(mutex);
  //   if (id < io_states_.size()) {
  //     io_states_[id] = state;
  //     return true;
  //   }
  //   return false;
  // }

  // bool getState(int id, bool &state) {
  //   std::lock_guard<std::mutex> lock(mutex);

  //   if (id > io_states_.size())
  //     return false;
  //   return io_states_[id];
  // }

  // bool getState(std::vector<bool> &states) {
  //   std::lock_guard<std::mutex> lock(mutex);
  //   states = io_states_;
  //   return true;
  // }

private:
  // std::vector<bool> io_states_;
  static constexpr int maxIdPort = 16;
  std::mutex mutex;

  IO_Service_Private *d_ptr;
};

#endif
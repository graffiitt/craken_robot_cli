#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "absl/log/check.h"
#include <grpcpp/grpcpp.h>
#include <grpcpp/server_builder.h>
#include <grpcpp/server_context.h>

#include "google/protobuf/empty.pb.h"
#include <proto/api_craken.grpc.pb.h>

#include "executor.h"
#include "ioservice.h"

#include "proto/api_craken.pb.h"
#include "registers.h"
#include "robot.h"
#include <QCoreApplication>

using google::protobuf::Empty;

using grpc::Server;
using grpc::ServerAsyncResponseWriter;
using grpc::ServerAsyncWriter;
using grpc::ServerBuilder;
using grpc::ServerCompletionQueue;
using grpc::ServerContext;
using grpc::Status;

using RPCService::IO;
using RPCService::StateResponce;
using RPCService::StatusRequest;
using RPCService::StatusResponce;

using RPCService::ExecCmdResponce;
using RPCService::ExecFuncRequest;
using RPCService::Executor;
using RPCService::LoadProgRequest;

using RPCService::AllRegistersResponse;
using RPCService::PositionEntry;
using RPCService::RegisterEntry;
using RPCService::RegisterService;

using RPCService::Robot;

class ServerImpl final {
public:
  ~ServerImpl() {
    server_->Shutdown();
    // Ждем завершения всех запросов
    for (auto &cq : completion_queues_) {
      cq->Shutdown();
    }
    // Ждем завершения всех потоков
    for (auto &thread : server_threads_) {
      if (thread.joinable()) {
        thread.join();
      }
    }
    std::cout << "Server shutdown complete" << std::endl;
    delete executor_prg;
  }

  // Запуск сервера
  void Run(size_t thread_count = 2) {

    executor_prg = new ExecutorPrg(&io_service);

    std::string server_address("0.0.0.0:8332");

    ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service_IO_);
    builder.RegisterService(&service_Executor_);
    builder.RegisterService(&service_Register_);
    builder.RegisterService(&service_Robot_);

    // Создаем CompletionQueue для каждого потока
    for (size_t i = 0; i < thread_count; ++i) {
      completion_queues_.push_back(builder.AddCompletionQueue());
    }
    server_ = builder.BuildAndStart();
    std::cout << "Server listening on " << server_address << std::endl;
    std::cout << "Using " << thread_count << " threads" << std::endl;

    // Запускаем потоки для обработки RPC
    for (size_t i = 0; i < thread_count; ++i) {
      server_threads_.emplace_back(&ServerImpl::HandleRpcs, this, i);
    }
  }

private:
  class CallData {
  public:
    virtual void Proceed() = 0;
    virtual ~CallData() = default;

    enum CallStatus { CREATE, PROCESS, FINISH };
    CallStatus status_{CREATE};
  };

  // Обработчик для setState RPC
  class SetStateCallData final : public CallData {
  public:
    SetStateCallData(IO::AsyncService *service, ServerCompletionQueue *cq,
                     IO_Service &io_service)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          io_service(io_service) {
      Proceed();
    }

    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestsetState(&ctx_, &request_, &responder_, cq_, cq_,
                                  this);
      } else if (status_ == PROCESS) {
        new SetStateCallData(service_, cq_, io_service);
        ProcessRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void ProcessRequest() {
      int id = request_.id();
      bool state = request_.state();

      auto status = io_service.setState(id, state);
      reply_.set_status(status);
      reply_.set_err(status ? "Ok" : "error");

      std::cout << "Port " << id << " set to " << (state ? "ON" : "OFF")
                << std::endl;
    }

    IO::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<StatusResponce> responder_;

    StatusRequest request_;
    StatusResponce reply_;

    IO_Service &io_service;
  };

  // Обработчик для getStates RPC
  class GetStatesCallData final : public CallData {
  public:
    GetStatesCallData(IO::AsyncService *service, ServerCompletionQueue *cq,
                      IO_Service &io_service)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          io_service(io_service) {
      Proceed();
    }

    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestgetStates(&ctx_, &request_, &responder_, cq_, cq_,
                                   this);
      } else if (status_ == PROCESS) {
        new GetStatesCallData(service_, cq_, io_service);
        ProcessRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void ProcessRequest() {
      // Собираем все состояния портов в вектор
      reply_.clear_state();

      std::vector<bool> states;
      if (!io_service.getState(states)) {
        reply_.set_err("error");
      } else {
        for (int i = 0; i < 16; i++) {
          reply_.add_state(states.at(i));
          // std::cout << "Port " << id << ": " << (state ? "ON" : "OFF");
        }
        reply_.set_err("ok");
      }

      // std::cout << "Returning states for " << reply_.state_size() << " ports"
      //           << std::endl;
    }

    IO::AsyncService *service_;
    ServerCompletionQueue *cq_;

    Empty request_;
    StateResponce reply_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<StateResponce> responder_;

    IO_Service &io_service;
  };

  // Обработчик для loadProgramm RPC
  class LoadProgrammCallData final : public CallData {
  public:
    LoadProgrammCallData(Executor::AsyncService *service,
                         ServerCompletionQueue *cq, ExecutorPrg *executor_prg)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          executor_prg(executor_prg) {
      Proceed();
    }

    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestloadProgramm(&ctx_, &request_, &responder_, cq_, cq_,
                                      this);
      } else if (status_ == PROCESS) {
        new LoadProgrammCallData(service_, cq_, executor_prg);
        ProcessRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void ProcessRequest() {
      // request_.id();
      bool status = executor_prg->loadProgramm(request_.id());
      reply_.set_status(status);
      char str[100];
      std::snprintf(str, sizeof str, "error load programm id %d",
                    request_.id());
      reply_.set_err(status ? "Ok" : str);
      std::cout << "Load program ID " << request_.id()
                << (status ? " succeeded" : " failed") << std::endl;
    }

    ExecutorPrg *executor_prg;
    LoadProgRequest request_;
    StatusResponce reply_;

    ServerContext ctx_;
    Executor::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerAsyncResponseWriter<StatusResponce> responder_;
  };

  class StateExecCallData final : public CallData {
  public:
    StateExecCallData(Executor::AsyncService *service,
                      ServerCompletionQueue *cq, ExecutorPrg *executor_prg)
        : CallData(), service_(service), cq_(cq), executor_prg(executor_prg),
          responder_(&ctx_) {
      Proceed();
    }

    void Proceed() override {
      if (status_ == CREATE) {
        service_->RequestexecCmdStream(&ctx_, &request_, &responder_, cq_, cq_,
                                       this);
        status_ = PROCESS;

      } else if (status_ == PROCESS) {

        new StateExecCallData(service_, cq_, executor_prg);
        status_ = FINISH;

        auto exec_state = executor_prg->getExecState();

        ExecCmdResponce response;

        response.set_stateio(exec_state.stateIO);
        response.set_ishold(exec_state.isHold);
        response.set_isstep(exec_state.isStep);
        response.set_isrunning(exec_state.isRunning);
        response.set_numbercmd(exec_state.currentCmdNum);
        response.set_err(exec_state.lastError);

        responder_.Finish(response, Status::OK, this);

      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

    // class StreamExecCallData final : public CallData {
    // public:
    //   StreamExecCallData(Executor::AsyncService *service,
    //                      ServerCompletionQueue *cq, ExecutorPrg
    //                      *executor_prg)
    //       : CallData(), service_(service), cq_(cq),
    //       executor_prg(executor_prg),
    //         responder_(&ctx_) {
    //     Proceed();
    //   }

    //   void Proceed() override {
    //     if (status_ == CREATE) {
    //       ctx_.AsyncNotifyWhenDone(this);
    //       service_->RequestexecCmdStream(&ctx_, &request_, &responder_, cq_,
    //       cq_,
    //                                      this);
    //       status_ = PROCESS;

    //     } else if (status_ == PROCESS) {

    //       if(!new_responder_created){
    //         new_responder_created = true;
    //         new StreamExecCallData(service_, cq_, executor_prg);
    //       }
    //         // логика получения команд из ExecutorPrg
    //         //   auto exec_state = executor_prg->getExecState();
    //         // std::cout << "Sent command number " << mcounter << std::endl;

    //         if(ctx_.IsCancelled()) {
    //             std::cout << "Client cancelled the stream" << std::endl;
    //             status_ = FINISH;
    //             return;
    //         }

    //         ExecCmdResponce response;

    //         response.set_numbercmd(mcounter);
    //         response.set_execmode(::RPCService::FuncEnum::EXECENUM_STEP);

    //         responder_.Write(response, this);
    //         mcounter++;
    //     } else {
    //       CHECK_EQ(status_, FINISH);
    //       std::cout << "Finished streaming exec commands" << std::endl;
    //       delete this;
    //     }
    //   }

  private:
    ExecutorPrg *executor_prg;
    Empty request_;
    ServerContext ctx_;
    Executor::AsyncService *service_;
    ServerCompletionQueue *cq_;
    grpc::ServerAsyncResponseWriter<RPCService::ExecCmdResponce> responder_;
  };

  class ExecFuncCallData final : public CallData {
  public:
    ExecFuncCallData(Executor::AsyncService *service, ServerCompletionQueue *cq,
                     ExecutorPrg *executor_prg)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          executor_prg(executor_prg) {
      Proceed();
    }
    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestexecFunction(&ctx_, &request_, &responder_, cq_, cq_,
                                      this);
      } else if (status_ == PROCESS) {
        new ExecFuncCallData(service_, cq_, executor_prg);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void processRequest() {
      std::cout << "Received exec function request: " << request_.funcenum()
                << std::endl;

      switch (request_.funcenum()) {
      case RPCService::FuncEnum::EXECENUM_RUN:
        executor_prg->runProgramm();
        break;
      case RPCService::FuncEnum::EXECENUM_STEP:
        executor_prg->changeModeExec();
        break;
      case RPCService::FuncEnum::EXECENUM_HOLD:
        executor_prg->stopProgramm();
        break;
      default:
        break;
      }
    }
    ExecutorPrg *executor_prg;
    ExecFuncRequest request_;
    Empty reply_;
    ServerContext ctx_;
    Executor::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerAsyncResponseWriter<Empty> responder_;
  };

  class WriteRegisterCallData final : public CallData {
  public:
    WriteRegisterCallData(RegisterService::AsyncService *service,
                          ServerCompletionQueue *cq, Register *registers)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          registers(registers) {
      Proceed();
    }

    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestwriteRegister(&ctx_, &request_, &responder_, cq_, cq_,
                                       this);
      } else if (status_ == PROCESS) {
        new WriteRegisterCallData(service_, cq_, registers);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    Register *registers;
    RegisterService::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<StatusResponce> responder_;
    RegisterEntry request_;
    StatusResponce reply_;

    void processRequest() {
      int id = request_.id();
      double value = request_.value();

      bool res = registers->setRegister(id, value);
      if (res) {

        reply_.set_status(res);
        reply_.set_err("Ok");
        std::cout << "Register " << id << " set to " << value << std::endl;
      } else {
        char str[100];
        std::snprintf(str, sizeof str, "error set register id %d", id);
        reply_.set_status(res);
        reply_.set_err(str);
        std::cout << "Failed to set register " << id << std::endl;
      }
    }
  };

  class WritePoseRegisterCallData final : public CallData {
  public:
    WritePoseRegisterCallData(RegisterService::AsyncService *service,
                              ServerCompletionQueue *cq,
                              PositionRegister *position_register)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          position_register(position_register) {
      Proceed();
    }
    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestwritePositionRegister(&ctx_, &request_, &responder_,
                                               cq_, cq_, this);
      } else if (status_ == PROCESS) {
        new WritePoseRegisterCallData(service_, cq_, position_register);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }
    void processRequest() {
      int id = request_.id();
      auto pos = request_.position();

      bool res = position_register->setPositionRegister(
          id, {pos.axis1(), pos.axis2(), pos.axis3(), pos.axis4()});

      if (res) {
        reply_.set_status(res);
        reply_.set_err("Ok");
        std::cout << "Position register " << id << " set to (" << pos.axis1()
                  << ", " << pos.axis2() << ", " << pos.axis3() << ", "
                  << pos.axis4() << ")" << std::endl;
      } else {
        char str[100];
        std::snprintf(str, sizeof str, "error set position register id %d", id);
        reply_.set_status(res);
        reply_.set_err(str);
        std::cout << "Failed to set position register " << id << std::endl;
      }
    }

  private:
    PositionRegister *position_register;
    RegisterService::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<StatusResponce> responder_;
    RPCService::PositionEntry request_;
    StatusResponce reply_;
  };

  class ReadAllRegistersCallData final : public CallData {
  public:
    ReadAllRegistersCallData(RegisterService::AsyncService *service,
                             ServerCompletionQueue *cq, Register *registers,
                             PositionRegister *position_register)
        : CallData(), service_(service), cq_(cq), responder_(&ctx_),
          registers(registers), position_register(position_register) {
      Proceed();
    }

    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestreadAllRegisters(&ctx_, &request_, &responder_, cq_,
                                          cq_, this);
      } else if (status_ == PROCESS) {
        new ReadAllRegistersCallData(service_, cq_, registers,
                                     position_register);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void processRequest() {
      for (int i = 0; i < 8; i++) {
        RegisterEntry *reg_entry = reply_.add_registers();
        reg_entry->set_id(i);
        reg_entry->set_value(registers->getRegister(i));
      }
      for (int i = 0; i < 8; i++) {
        PositionEntry *pos_entry = reply_.add_positions();
        pos_entry->set_id(i);
        RPCService::RobotPosition *pos = pos_entry->mutable_position();
        auto pose = position_register->getPositionRegister(i);
        pos->set_axis1(pose.j1);
        pos->set_axis2(pose.j2);
        pos->set_axis3(pose.j3);
        pos->set_axis4(pose.j4);
      }
      reply_.set_err("ok");
    }

    Register *registers;
    PositionRegister *position_register;
    RegisterService::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<AllRegistersResponse> responder_;
    Empty request_;
    AllRegistersResponse reply_;
  };

  class RobotMoveAxis final : public CallData {
  public:
    RobotMoveAxis(Robot::AsyncService *service, ServerCompletionQueue *cq,
                  Service::Robot *robot)
        : CallData(), cq_(cq), responder_(&ctx_), robot(robot), service_(service) {
      Proceed();
    }
    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestmoveSingleAxis(&ctx_, &request_, &responder_, cq_, cq_,
                                        this);
      } else if (status_ == PROCESS) {
        new RobotMoveAxis(service_, cq_, robot);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void processRequest() {
      std::cout << "Received move axis request: axis " << request_.axis()
                << ", pos " << request_.value() << " speed " << request_.speed()
                << " acc " << request_.acc() << std::endl;
      robot->setParams(request_.acc(), request_.speed());
      robot->moveAxis(request_.axis(), request_.value());
    }
    Robot::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<StatusResponce> responder_;
    RPCService::SingleAxisMove request_;
    StatusResponce reply_;
    Service::Robot *robot;
  };

  class StopRobot final : public CallData {
  public:
    StopRobot(Robot::AsyncService *service, ServerCompletionQueue *cq,
              Service::Robot *robot)
        : CallData(), cq_(cq), responder_(&ctx_), robot(robot), service_(service) {
      Proceed();
    }
    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequeststopMovement(&ctx_, &request_, &responder_, cq_, cq_,
                                      this);
      } else if (status_ == PROCESS) {
        new StopRobot(service_, cq_, robot);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void processRequest() {
      std::cout << "Received stop robot request" << std::endl;
      robot->stop();
    }
    Robot::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<StatusResponce> responder_;
    Empty request_;
    StatusResponce reply_;
    Service::Robot *robot;
  };

  class GetPoseRobot final : public CallData {
  public:
    GetPoseRobot(Robot::AsyncService *service, ServerCompletionQueue *cq,
                 Service::Robot *robot)
        : CallData(), cq_(cq), responder_(&ctx_), robot(robot), service_(service) {
      Proceed();
    }
    void Proceed() override {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestgetRobotPosition(&ctx_, &request_, &responder_, cq_,
                                          cq_, this);
      } else if (status_ == PROCESS) {
        new GetPoseRobot(service_, cq_, robot);
        processRequest();
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
      } else {
        CHECK_EQ(status_, FINISH);
        delete this;
      }
    }

  private:
    void processRequest() {
      // std::cout << "Received get pose request" << std::endl;
      auto pose = robot->getPose();
      if(pose.size() != 4) {
        reply_.set_err("error getting pose");
        return;
      }
      auto response_pose = reply_.mutable_position();
      response_pose->set_axis1(pose.at(0));
      response_pose->set_axis2(pose.at(1));
      response_pose->set_axis3(pose.at(2));
      response_pose->set_axis4(pose.at(3));
      reply_.set_err("ok");
    }

    Robot::AsyncService *service_;
    ServerCompletionQueue *cq_;
    ServerContext ctx_;
    ServerAsyncResponseWriter<RPCService::RobotPositionResponse> responder_;
    Empty request_;
    RPCService::RobotPositionResponse reply_;
    Service::Robot *robot;
  };

  void HandleRpcs(size_t thread_index) {
    void *tag;
    bool ok;

    // Создаем начальные экземпляры обработчиков для каждого типа RPC
    new SetStateCallData(&service_IO_, completion_queues_[thread_index].get(),
                         io_service);
    new GetStatesCallData(&service_IO_, completion_queues_[thread_index].get(),
                          io_service);

    new LoadProgrammCallData(&service_Executor_,
                             completion_queues_[thread_index].get(),
                             executor_prg);

    new StateExecCallData(&service_Executor_,
                          completion_queues_[thread_index].get(), executor_prg);

    new ExecFuncCallData(&service_Executor_,
                         completion_queues_[thread_index].get(), executor_prg);

    new WriteRegisterCallData(&service_Register_,
                              completion_queues_[thread_index].get(),
                              executor_prg->getGlobalRegisters());

    new WritePoseRegisterCallData(&service_Register_,
                                  completion_queues_[thread_index].get(),
                                  executor_prg->getGlobalPositionRegister());

    new ReadAllRegistersCallData(&service_Register_,
                                 completion_queues_[thread_index].get(),
                                 executor_prg->getGlobalRegisters(),
                                 executor_prg->getGlobalPositionRegister());

    new RobotMoveAxis(&service_Robot_, completion_queues_[thread_index].get(),
                      &robot);

    new StopRobot(&service_Robot_, completion_queues_[thread_index].get(),
                  &robot);

    new GetPoseRobot(&service_Robot_, completion_queues_[thread_index].get(),
                     &robot);

    std::cout << "Thread " << thread_index << " started handling RPCs"
              << std::endl;

    while (true) {
      // Блокируемся, ожидая следующего события
      bool success = completion_queues_[thread_index]->Next(&tag, &ok);

      if (!success) {
        // CompletionQueue был отключен
        std::cout << "Thread " << thread_index << " shutting down" << std::endl;
        break;
      }
      if (!ok) {
        // Событие было отменено
        std::cout << "Event was cancelled in thread " << thread_index
                  << std::endl;
        delete static_cast<CallData *>(tag);
        continue;
      }

      // Вызываем обработчик события
      static_cast<CallData *>(tag)->Proceed();
    }
  }

  IO::AsyncService service_IO_;
  Executor::AsyncService service_Executor_;
  RegisterService::AsyncService service_Register_;
  Robot::AsyncService service_Robot_;

  std::unique_ptr<Server> server_;
  std::vector<std::unique_ptr<ServerCompletionQueue>> completion_queues_;
  std::vector<std::thread> server_threads_;

  IO_Service io_service;
  ExecutorPrg *executor_prg;
  Service::Robot robot;
};

int main(int argc, char **argv) {

  QCoreApplication app(argc, argv);

  ServerImpl server;

  // Параметры конфигурации
  size_t thread_count = 4;

  server.Run(thread_count);
  app.exec();
  return 0;
}
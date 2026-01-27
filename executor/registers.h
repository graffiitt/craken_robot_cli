#ifndef REGISTERS_H
#define REGISTERS_H

class BaseRegister {
public:
  virtual double getRegister(int id) { return 0.0; };
  virtual void setRegister(int id, double value) {};

  virtual double getPositionRegister(int id, int idAxis) { return 0.0; };
  virtual void setPositionRegister(int id, int idAxis, double value) {};
};

class Register : public BaseRegister {
public:

};

class PositionRegister : public BaseRegister {
public:
};

#endif
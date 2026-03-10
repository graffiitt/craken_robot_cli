#ifndef REGISTERS_H
#define REGISTERS_H

#include <QDataStream>
#include <QDebug>
#include <QFile>
#include <QVector>

struct Pose {
  double j1;
  double j2;
  double j3;
  double j4;

  // Операторы сериализации
  friend QDataStream &operator<<(QDataStream &out, const Pose &pose) {
    out << pose.j1 << pose.j2 << pose.j3 << pose.j4;
    return out;
  }

  friend QDataStream &operator>>(QDataStream &in, Pose &pose) {
    in >> pose.j1 >> pose.j2 >> pose.j3 >> pose.j4;
    return in;
  }
};

class BaseRegister {
public:
  virtual double getRegister(int id) { return 0.0; };
  virtual bool setRegister(int id, double value) { return false; };

  virtual double getPositionRegister(int id, int idAxis) { return 0.0; };
  virtual bool setPositionRegister(int id, int idAxis, double value){ return false;};
};

class Register : public BaseRegister {
public:
  explicit Register() {
    if (!loadFromFile("register.bin")) {
      initTable();
    }
  }
  ~Register() { saveToFile("register.bin"); }

  double getRegister(int id) override {
    if (id < table.size())
      return table[id];
    return 0.0;
  }

  bool setRegister(int id, double value) override {
    if (id < table.size()) {
      table[id] = value;
      saveToFile("register.bin");
      return true;
    }
    return false;
  }

private:
  QVector<int> table;

  bool saveToFile(const QString &filename) {
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
      qDebug() << "Couldn't open save file.";
      return false;
    }
    QDataStream out(&file);
    out << table;
    file.close();
    return true;
  }

  bool loadFromFile(const QString &filename) {
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
      qDebug() << "Couldn't open load file.";
      return false;
    }
    QDataStream in(&file);
    in >> table;
    file.close();
    return true;
  }

  void initTable() {
    table.resize(8);
    for (int &value : table) {
      value = 0;
    }
  }
};

class PositionRegister : public BaseRegister {
public:
  explicit PositionRegister() {
    if (!loadFromFile("position_register.bin")) {
      initTable();
    }
  }
  ~PositionRegister() { saveToFile("position_register.bin"); }

  Pose getPositionRegister(int id) {
    if (id < table.size())
      return table[id];
    return Pose();
  }

  double getPositionRegister(int id, int idAxis) override {
    if (id < table.size())
      return ((double *)(&(table[id])))[idAxis];
    return 0.0;
  }

  bool setPositionRegister(int id, int idAxis, double value) override {
    if (id < table.size()) {
      // table[id].j1 = value;
      ((double *)(&(table[id])))[idAxis] = value;
      saveToFile("position_register.bin");
      return true;
    }
    return false;
  }

  bool setPositionRegister(int id, Pose pose) {
    if (id < table.size()) {
      table[id] = pose;
      saveToFile("position_register.bin");
      return true;
    }
    return false;
    }

private:
  QVector<Pose> table;

  bool saveToFile(const QString &filename) {
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
      qDebug() << "Couldn't open save file for PositionRegister.";
      return false;
    }
    QDataStream out(&file);
    out << table;
    file.close();
    return true;
  }

  bool loadFromFile(const QString &filename) {
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
      qDebug() << "Couldn't open load file for PositionRegister.";
      return false;
    }
    QDataStream in(&file);
    in >> table;
    file.close();
    return true;
  }

  void initTable() {
    table.resize(8);
    for (Pose &pose : table) {
      pose.j1 = 0.0;
      pose.j2 = 0.0;
      pose.j3 = 0.0;
      pose.j4 = 0.0;
    }
  }
};

#endif
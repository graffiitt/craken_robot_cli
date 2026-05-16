#include "../robot/planner.h"
#include <QList>
#include <QString>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

static constexpr double DEG2RAD = M_PI / 180.0;

struct TestCase {
  QString name;
  QList<double> start;
  QList<double> end;
  double acc;
};

bool checkPlan(const QList<QList<Point_t>> &plans, const QList<double> &start,
               const QList<double> &end) {
  const double EPS = 1e-3;
  int n = start.size();
  if (plans.size() != n)
    return false;
  int len = plans[0].size();
  for (int i = 0; i < n; ++i) {
    if (plans[i].size() != len)
      return false;
  }

  for (int i = 0; i < n; ++i) {
    const auto &traj = plans[i];
    double s0 = start[i];
    double sf = end[i];
    double sign = (sf >= s0) ? 1.0 : -1.0;
    double d = std::abs(sf - s0);
    const Point_t &last = traj.back();
    if (std::abs(last.angle - sf) > EPS)
      return false;
    if (std::abs(last.speed) > EPS)
      return false;
    double prev_disp = 0.0;
    for (size_t k = 0; k < traj.size(); ++k) {
      double disp = sign * (traj[k].angle - s0);
      if (disp + 1e-6 < prev_disp)
        return false;
      if (disp > d + 1e-3)
        return false;
      prev_disp = disp;
      if (traj[k].speed < -1e-6)
        return false;
    }
  }
  return true;
}

int main() {

  TestCase tc{"example", 
    {0.0 * DEG2RAD, 0.0 * DEG2RAD, 0.0 * DEG2RAD, 0.0 * DEG2RAD}, 
    {90.0 * DEG2RAD, -45.0 * DEG2RAD, 0.0 * DEG2RAD, 0.0 * DEG2RAD}, 
    10.0};
  auto plans = Planner::getPlan(tc.start, tc.end, tc.acc);
  std::cout << "Example plan:\n";
  for (size_t i = 0; i < plans.size(); ++i) {
    std::cout << "Joint " << i + 1 << ":\n";
    for (const auto &p : plans[i]) {
      std::cout << "  Angle: " << p.angle << " rad, Speed: " << p.speed
                << " rad/s\n";
    }
  }

  return 0;
}

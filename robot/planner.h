#ifndef PLANNER_H
#define PLANNER_H

#include <QList>
#include <cmath>
#include <algorithm>

struct Point_t {
  double angle;
  double speed;
};

class Planner {
public:
  Planner() = default;
  // const QList<double> - [0] -> joint1
  //                       [1] -> joint2
  //                       [2] -> joint3
  //                       [3] -> joint4
  static QList<QList<Point_t>> getPlan(const QList<double> &pointStart,
                                       const QList<double> &pointEnd, double acc) {
    const double dt = 0.01; // sample time (s)
    const double EPS = 1e-9;

    const int n = pointStart.size();
    QList<QList<Point_t>> plans;
    plans.reserve(n);
    if (n == 0 || pointEnd.size() != n) return plans;

    // distances per axis and signs
    std::vector<double> d(n);
    std::vector<int> sign(n);
    for (int i = 0; i < n; ++i) {
      double delta = pointEnd[i] - pointStart[i];
      sign[i] = (delta >= 0) ? 1 : -1;
      d[i] = std::abs(delta);
    }

    // per-axis limits
    std::vector<double> a(n, std::max(acc, 1e-6));
    std::vector<double> vmax(n, maxSpeed);

    // compute minimal time per axis
    std::vector<double> Tmin(n);
    for (int i = 0; i < n; ++i) {
      if (d[i] <= EPS) { Tmin[i] = 0.0; continue; }
      double a_i = a[i];
      double v_tri = std::sqrt(a_i * d[i]);
      if (v_tri <= vmax[i]) {
        // triangular profile
        Tmin[i] = 2.0 * std::sqrt(d[i] / a_i);
      } else {
        // trapezoidal: accelerate to vmax, cruise, decelerate
        double d_acc = vmax[i] * vmax[i] / (2.0 * a_i);
        if (d[i] >= 2.0 * d_acc) {
          double t_acc = vmax[i] / a_i;
          double t_cruise = (d[i] - 2.0 * d_acc) / vmax[i];
          Tmin[i] = 2.0 * t_acc + t_cruise;
        } else {
          // cannot reach vmax, fallback to triangular
          Tmin[i] = 2.0 * std::sqrt(d[i] / a_i);
        }
      }
    }

    // synchronized time
    double Tsync = 0.0;
    for (double t : Tmin) Tsync = std::max(Tsync, t);
    if (Tsync <= EPS) {
      // no movement: return single-point trajectories with zero speed
      for (int i = 0; i < n; ++i) {
        QList<Point_t> traj;
        Point_t p{pointStart[i], 0.0};
        traj.append(p);
        plans.append(traj);
      }
      return plans;
    }

    // For each axis compute peak velocity v_p that fits into Tsync
    std::vector<double> vp(n, 0.0);
    std::vector<double> t1(n, 0.0), tc(n, 0.0);
    for (int i = 0; i < n; ++i) {
      if (d[i] <= EPS) { vp[i] = 0.0; t1[i] = tc[i] = 0.0; continue; }
      double a_i = a[i];
      // Solve quadratic for v_p: (1/a_i) v^2 - Tsync*v + d = 0
      double disc = Tsync * Tsync - 4.0 * d[i] / a_i;
      if (disc < 0) disc = 0; // numerical guard
      double sqrt_disc = std::sqrt(disc);
      double v_candidate = (a_i / 2.0) * (Tsync - sqrt_disc);
      // clamp to vmax
      if (v_candidate > vmax[i]) v_candidate = vmax[i];
      vp[i] = v_candidate;
      t1[i] = (vp[i] / a_i);
      tc[i] = Tsync - 2.0 * t1[i];
      if (tc[i] < 0) tc[i] = 0.0; // numerical safety
    }

    // sample trajectory at dt for each axis
    int steps = static_cast<int>(std::ceil(Tsync / dt)) + 1;
    for (int i = 0; i < n; ++i) {
      QList<Point_t> traj;
      traj.reserve(steps);
      double a_i = a[i];
      double v_p = vp[i];
      double t_acc = t1[i];
      double t_cruise = tc[i];
      for (int k = 0; k <= steps; ++k) {
        double t = k * dt;
        if (t > Tsync) t = Tsync;
        double s = 0.0;
        double v = 0.0;
        if (t <= t_acc) {
          v = a_i * t;
          s = 0.5 * a_i * t * t;
        } else if (t <= t_acc + t_cruise) {
          v = v_p;
          s = 0.5 * a_i * t_acc * t_acc + v_p * (t - t_acc);
        } else {
          double td = t - t_acc - t_cruise;
          v = std::max(0.0, v_p - a_i * td);
          s = 0.5 * a_i * t_acc * t_acc + v_p * t_cruise + v_p * td - 0.5 * a_i * td * td;
        }
        if (s > d[i]) s = d[i];
        double angle = pointStart[i] + sign[i] * s;
        Point_t p{angle, v};
        traj.append(p);
        if (t >= Tsync - 1e-12) break;
      }
      plans.append(traj);
    }

    return plans;
  }

private:
  static constexpr double maxSpeed = 100;
  static constexpr double maxAcc = 50;
};

#endif // PLANNER_H
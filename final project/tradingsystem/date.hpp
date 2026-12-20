#ifndef TRADING_DATE_HPP_
#define TRADING_DATE_HPP_
#include <chrono>
#include <ostream>
// C++20 replacement for the starter's sole Boost dependency.
class date {
 public:
  date() : value_(std::chrono::year{1970}/1/1) {}
  date(int y, unsigned m, unsigned d)
      : value_(std::chrono::year{y}/m/d) {
    if (!value_.ok()) throw std::invalid_argument("invalid date");
  }
  std::chrono::year_month_day value() const { return value_; }
  friend std::ostream& operator<<(std::ostream& out, const date& d) {
    return out << int(d.value_.year()) << '-' << unsigned(d.value_.month())
               << '-' << unsigned(d.value_.day());
  }
 private:
  std::chrono::year_month_day value_;
};
#endif

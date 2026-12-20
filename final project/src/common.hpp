#ifndef TREASURY_COMMON_HPP_
#define TREASURY_COMMON_HPP_
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <utility>
#include "products.hpp"
#include "pricingservice.hpp"
#include "executionservice.hpp"
#include "riskservice.hpp"
#include "streamingservice.hpp"
#include "inquiryservice.hpp"
#include "historicaldataservice.hpp"
namespace treasury {
inline void Require(bool ok, const std::string& message) {
  if (!ok) throw std::runtime_error(message);
}
inline std::vector<std::string> Split(const std::string& text, char delim = ',') {
  std::vector<std::string> fields;
  std::istringstream in(text);
  for (std::string field; std::getline(in, field, delim);) fields.push_back(field);
  return fields;
}
inline long Integer(const std::string& s) {
  size_t end = 0;
  long n = std::stol(s, &end);
  Require(end == s.size(), "invalid integer: " + s);
  return n;
}
inline int Ticks(const std::string& s) {
  auto dash = s.find('-');
  Require(dash != std::string::npos && s.size() == dash + 4,
          "invalid Treasury price: " + s);
  int whole = static_cast<int>(Integer(s.substr(0, dash)));
  int part = static_cast<int>(Integer(s.substr(dash + 1, 2)));
  char last = s.back();
  Require(whole >= 0 && part < 32 && part >= 0 &&
          (last == '+' || (last >= '0' && last <= '7')), "invalid fraction");
  return whole * 256 + part * 8 + (last == '+' ? 4 : last - '0');
}
inline std::string Fraction(double value) {
  long ticks = std::lround(value * 256);
  Require(ticks >= 0 && std::abs(value * 256 - ticks) < 1e-6,
          "price must lie on 1/256 grid");
  std::ostringstream out;
  int last = ticks % 8;
  out << ticks / 256 << '-' << std::setw(2) << std::setfill('0')
      << (ticks % 256) / 8;
  if (last == 4) out << '+'; else out << last;
  return out.str();
}
inline std::string Timestamp() {
  auto now = std::chrono::system_clock::now();
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
      now.time_since_epoch()).count();
  std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm utc{};
  gmtime_r(&t, &utc);
  std::ostringstream out;
  out << std::put_time(&utc, "%Y-%m-%dT%H:%M:%S") << '.'
      << std::setw(3) << std::setfill('0') << ms % 1000 << 'Z';
  return out.str();
}
struct Security {
  std::string tenor;
  Bond bond;
  double yield;
};
inline const std::vector<Security>& Securities() {
  static const std::vector<Security> securities = {
    {"2Y", Bond("91282CPL9", CUSIP, "T", .03375f, date(2027,11,30)), .03489},
    {"3Y", Bond("91282CPK1", CUSIP, "T", .035f, date(2028,11,15)), .03579},
    {"5Y", Bond("91282CPN5", CUSIP, "T", .035f, date(2030,11,30)), .03562},
    {"7Y", Bond("91282CPM7", CUSIP, "T", .0375f, date(2032,11,30)), .03781},
    {"10Y", Bond("91282CPJ4", CUSIP, "T", .04f, date(2035,11,15)), .04074},
    {"20Y", Bond("912810UQ9", CUSIP, "T", .04625f, date(2045,11,15)), .04706},
    {"30Y", Bond("912810UP1", CUSIP, "T", .04625f, date(2055,11,15)), .04694}};
  return securities;
}
inline const Security& Lookup(const std::string& id) {
  for (const auto& security : Securities())
    if (security.bond.GetProductId() == id) return security;
  throw std::runtime_error("unknown CUSIP: " + id);
}
// Semiannual actual/actual coupon-period discounting at fixed 2025-12-01 settlement.
inline double DirtyPrice(const Security& s, double yield) {
  using namespace std::chrono;
  auto settle = sys_days(year{2025}/12/1);
  auto maturity = s.bond.GetMaturityDate().value();
  std::vector<sys_days> payments;
  auto payment = maturity;
  while (sys_days(payment) > settle) {
    payments.push_back(sys_days(payment));
    payment -= months{6};
    if (maturity.day() == day{30} || !payment.ok()) payment = year_month_day(payment.year()/payment.month()/last);
  }
  double fraction = double((payments.back() - settle).count()) /
                    double((payments.back() - sys_days(payment)).count());
  double price = 0;
  for (size_t i = 0; i < payments.size(); ++i) {
    double cash = 100 * s.bond.GetCoupon() / 2;
    if (i == 0) cash += 100;
    double periods = fraction + payments.size() - 1 - i;
    price += cash / std::pow(1 + yield / 2, periods);
  }
  return price;
}
inline double UnitPv01(const Security& s) {
  return (DirtyPrice(s, s.yield - .0001) -
          DirtyPrice(s, s.yield + .0001)) / 200;
}
inline int MidTicks(long index) {
  long phase = index % 1024;
  return 99 * 256 + static_cast<int>(phase <= 512 ? phase : 1024 - phase);
}
inline int SpreadTicks(long index) {
  static constexpr int cycle[] = {2,4,6,8,6,4};
  return cycle[index % 6];
}
inline std::string ProductKey(const auto& value) {
  return value.GetProduct().GetProductId();
}
// Reusable implementation of the supplied Service contract. No default insertion.
template<class V, class Base = Service<std::string, V>>
class Store : public Base {
 public:
  explicit Store(std::function<std::string(const V&)> key =
                 [](const V& v) { return ProductKey(v); }) : key_(std::move(key)) {}
  V& GetData(std::string key) override { return data_.at(key); }
  void AddListener(ServiceListener<V>* listener) override {
    Require(listener != nullptr, "null listener");
    listeners_.push_back(listener);
  }
  const std::vector<ServiceListener<V>*>& GetListeners() const override {
    return listeners_;
  }
  void OnMessage(V& value) override {
    std::string key = key_(value);
    bool added = data_.find(key) == data_.end();
    data_.insert_or_assign(key, value);
    // Deliver the event copy: reentrant inquiry transitions cannot mutate it.
    V event(value);
    for (auto* listener : listeners_) {
      if (added) listener->ProcessAdd(event);
      else listener->ProcessUpdate(event);
    }
  }
 protected:
  std::unordered_map<std::string, V> data_;
 private:
  std::function<std::string(const V&)> key_;
  std::vector<ServiceListener<V>*> listeners_;
};
template<class V>
class Listener final : public ServiceListener<V> {
 public:
  explicit Listener(std::function<void(V&)> callback) : callback_(std::move(callback)) {}
  void ProcessAdd(V& v) override { callback_(v); }
  void ProcessUpdate(V& v) override { callback_(v); }
  void ProcessRemove(V&) override {}
 private:
  std::function<void(V&)> callback_;
};
}  // namespace treasury
#endif

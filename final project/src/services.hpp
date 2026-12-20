#ifndef TREASURY_SERVICES_HPP_
#define TREASURY_SERVICES_HPP_
#include "common.hpp"
namespace treasury {
using BondPrice = Price<Bond>;
using BondBook = OrderBook<Bond>;
using BondTrade = Trade<Bond>;
using BondPosition = Position<Bond>;
using BondRisk = PV01<Bond>;
using BondExecution = ExecutionOrder<Bond>;
using BondStream = PriceStream<Bond>;
using BondInquiry = Inquiry<Bond>;
class BondPricingService final : public Store<BondPrice, PricingService<Bond>> {};
class BondTradeBookingService final : public Store<BondTrade, TradeBookingService<Bond>> {
 public:
  BondTradeBookingService() : Store([](const auto& t) { return t.GetTradeId(); }) {}
  void BookTrade(const BondTrade& trade) override {
    Require(data_.find(trade.GetTradeId()) == data_.end(), "duplicate trade ID");
    auto copy = trade;
    OnMessage(copy);
  }
  void OnMessage(BondTrade& trade) override {
    Require(data_.find(trade.GetTradeId()) == data_.end(), "duplicate trade ID");
    Store::OnMessage(trade);
  }
};
class BondPositionService final : public Store<BondPosition, PositionService<Bond>> {
 public:
  void AddTrade(const BondTrade& trade) override {
    auto it = data_.find(ProductKey(trade));
    auto position = it == data_.end() ? BondPosition(trade.GetProduct()) : it->second;
    position.Add(trade.GetBook(), (trade.GetSide() == BUY ? 1 : -1) * trade.GetQuantity());
    OnMessage(position);
  }
};
class BondRiskService final : public Store<BondRisk, RiskService<Bond>> {
 public:
  void AddPosition(BondPosition& position) override {
    BondRisk risk(position.GetProduct(), UnitPv01(Lookup(ProductKey(position))),
                  position.GetAggregatePosition());
    OnMessage(risk);
  }
  const PV01<BucketedSector<Bond>>& GetBucketedRisk(
      const BucketedSector<Bond>& sector) const override {
    double dollars = 0;
    for (const auto& bond : sector.GetProducts()) {
      auto it = data_.find(bond.GetProductId());
      if (it != data_.end()) dollars += it->second.GetPV01() * it->second.GetQuantity();
    }
    auto risk = PV01<BucketedSector<Bond>>(sector, dollars, 1);
    return buckets_.insert_or_assign(sector.GetName(), risk).first->second;
  }
 private:
  mutable std::map<std::string, PV01<BucketedSector<Bond>>> buckets_;
};
inline std::vector<BucketedSector<Bond>> Sectors() {
  const auto& s = Securities();
  return {{{s[0].bond,s[1].bond},"FrontEnd"},
          {{s[2].bond,s[3].bond,s[4].bond},"Belly"},
          {{s[5].bond,s[6].bond},"LongEnd"}};
}
class BondMarketDataService final : public Store<BondBook, MarketDataService<Bond>> {
 public:
  const BidOffer& GetBestBidOffer(const std::string& id) override {
    const auto& book = GetData(id);
    Require(!book.GetBidStack().empty() && !book.GetOfferStack().empty(), "empty book");
    auto bid = *std::max_element(book.GetBidStack().begin(), book.GetBidStack().end(),
        [](const Order& a, const Order& b) { return a.GetPrice() < b.GetPrice(); });
    auto offer = *std::min_element(book.GetOfferStack().begin(), book.GetOfferStack().end(),
        [](const Order& a, const Order& b) { return a.GetPrice() < b.GetPrice(); });
    return best_.insert_or_assign(id, BidOffer(bid, offer)).first->second;
  }
  const BondBook& AggregateDepth(const std::string& id) override {
    auto& book = GetData(id);
    std::map<double, long, std::greater<double>> bids;
    std::map<double, long> offers;
    for (const auto& o : book.GetBidStack()) bids[o.GetPrice()] += o.GetQuantity();
    for (const auto& o : book.GetOfferStack()) offers[o.GetPrice()] += o.GetQuantity();
    std::vector<Order> b, a;
    for (const auto& [p,q] : bids) b.emplace_back(p,q,BID);
    for (const auto& [p,q] : offers) a.emplace_back(p,q,OFFER);
    return depth_.insert_or_assign(id, BondBook(book.GetProduct(),b,a)).first->second;
  }
 private:
  std::map<std::string, BidOffer> best_;
  std::map<std::string, BondBook> depth_;
};
class AlgoExecution {
 public:
  explicit AlgoExecution(BondExecution order)
      : order_(std::make_shared<BondExecution>(std::move(order))) {}
  const BondExecution& GetOrder() const { return *order_; }
  const Bond& GetProduct() const { return order_->GetProduct(); }
 private:
  std::shared_ptr<BondExecution> order_;
};
class AlgoStream {
 public:
  explicit AlgoStream(BondStream stream)
      : stream_(std::make_shared<BondStream>(std::move(stream))) {}
  const BondStream& GetStream() const { return *stream_; }
  const Bond& GetProduct() const { return stream_->GetProduct(); }
 private:
  std::shared_ptr<BondStream> stream_;
};
class BondAlgoExecutionService final : public Store<AlgoExecution> {
 public:
  void ProcessBook(BondBook& book) {
    const auto& bid = book.GetBidStack().front();
    const auto& ask = book.GetOfferStack().front();
    if (std::lround((ask.GetPrice() - bid.GetPrice()) * 256) != 2) return;
    bool buy = (counts_[ProductKey(book)]++ % 2 == 0);
    const auto& crossed = buy ? ask : bid;
    BondExecution order(book.GetProduct(), buy ? BID : OFFER,
                        "H" + std::to_string(++executions), MARKET,
                        crossed.GetPrice(), crossed.GetQuantity(), 0, "", false);
    // Compare equal quantities against unconditional crossing at average cycle spread.
    savings += (5.0 - 2) / 512 * crossed.GetQuantity() / 100;
    AlgoExecution algo(order);
    OnMessage(algo);
  }
  long executions = 0;
  double savings = 0;
 private:
  std::unordered_map<std::string, long> counts_;
};
class BondExecutionService final : public Store<BondExecution, ExecutionService<Bond>> {
 public:
  Connector<BondExecution>* publisher = nullptr;
  void ExecuteOrder(const BondExecution& order, Market) override {
    auto copy = order;
    OnMessage(copy);
    if (publisher) publisher->Publish(copy);
  }
};
class BondStreamingService final : public Store<BondStream, StreamingService<Bond>> {
 public:
  Connector<BondStream>* publisher = nullptr;
  void PublishPrice(const BondStream& stream) override {
    auto copy = stream;
    OnMessage(copy);
    if (publisher) publisher->Publish(copy);
  }
};
class BondAlgoStreamingService final : public Store<AlgoStream> {
 public:
  // Dependencies are read-only market/position queries, not trade mutation paths.
  BondPositionService* positions = nullptr;
  BondMarketDataService* market = nullptr;
  std::function<void(const BondTrade&)> fill;
  void ProcessPrice(BondPrice& price) {
    long inventory = 0;
    try { inventory = positions->GetData(ProductKey(price)).GetAggregatePosition(); }
    catch (const std::out_of_range&) {}
    // Two-tick reservation-price shift away from existing inventory.
    int shift = inventory > 0 ? -2 : inventory < 0 ? 2 : 0;
    double center = price.GetMid() + shift / 256.0;
    PriceStreamOrder bid(center - price.GetBidOfferSpread()/2, 1000000,2000000,BID);
    PriceStreamOrder ask(center + price.GetBidOfferSpread()/2, 1000000,2000000,OFFER);
    AlgoStream algo(BondStream(price.GetProduct(),bid,ask));
    OnMessage(algo);
    if (!market || !fill || inventory == 0) return;
    const auto& top = market->GetBestBidOffer(ProductKey(price));
    // Execute only a marketable reducing side, bounded by displayed liquidity/inventory.
    bool sell = inventory > 0 && ask.GetPrice() <= top.GetBidOrder().GetPrice();
    bool buy = inventory < 0 && bid.GetPrice() >= top.GetOfferOrder().GetPrice();
    if (!sell && !buy) return;
    long qty = std::min({std::labs(inventory),1000000L,
        sell ? top.GetBidOrder().GetQuantity() : top.GetOfferOrder().GetQuantity()});
    double px = sell ? top.GetBidOrder().GetPrice() : top.GetOfferOrder().GetPrice();
    // Price improvement relative to the submitted limit.
    double quote = sell ? ask.GetPrice() : bid.GetPrice();
    quote_improvement += std::abs(quote - px) * qty / 100;
    reduced_notional += qty;
    ++fills;
    fill(BondTrade(price.GetProduct(),"S" + std::to_string(fills),px,
                   "TRSY" + std::to_string((fills-1)%3+1),qty,sell ? SELL : BUY));
  }
  long fills = 0;
  long reduced_notional = 0;
  double quote_improvement = 0;
};
class GUIService final : public Store<BondPrice> {
 public:
  explicit GUIService(const std::filesystem::path& path) : file_(path) {
    Require(bool(file_), "cannot open GUI output");
  }
  void OnMessage(BondPrice& price) override {
    data_.insert_or_assign(ProductKey(price), price);
    if (ProductKey(price) != Securities().back().bond.GetProductId()) return;
    auto now = std::chrono::steady_clock::now();
    if (count_ && now - last_ < std::chrono::milliseconds(300)) return;
    if (count_ == 100) {
      last_ = now;
      Store::OnMessage(price);
      return;
    }
    ++count_;
    const auto& sample = GetData(Securities()[(count_-1)%Securities().size()].bond.GetProductId());
    file_ << Timestamp() << ',' << ProductKey(sample) << ',' << Fraction(sample.GetMid())
          << ',' << Fraction(sample.GetBidOfferSpread()) << '\n';
    file_.flush();
    // Start the next interval after logging, before variable display I/O.
    last_ = std::chrono::steady_clock::now();
    Store::OnMessage(price);
  }
  int count() const { return count_; }
 private:
  std::ofstream file_;
  int count_ = 0;
  std::chrono::steady_clock::time_point last_{};
};
class BondInquiryService final : public Store<BondInquiry, InquiryService<Bond>> {
 public:
  BondInquiryService() : Store([](const auto& i) { return i.GetInquiryId(); }) {}
  Connector<BondInquiry>* publisher = nullptr;
  void OnMessage(BondInquiry& inquiry) override {
    auto it = data_.find(inquiry.GetInquiryId());
    if (it == data_.end()) Require(inquiry.GetState() == RECEIVED,"inquiry must start RECEIVED");
    else Require((it->second.GetState() == RECEIVED &&
                  (inquiry.GetState() == QUOTED || inquiry.GetState() == REJECTED)) ||
                 (it->second.GetState() == QUOTED &&
                  (inquiry.GetState() == DONE || inquiry.GetState() == CUSTOMER_REJECTED)),
                 "invalid inquiry transition");
    Store::OnMessage(inquiry);
  }
  void SendQuote(const std::string& id, double price) override {
    const auto& i = GetData(id);
    Require(i.GetState() == RECEIVED && publisher, "cannot quote inquiry");
    BondInquiry quote(id,i.GetProduct(),i.GetSide(),i.GetQuantity(),price,RECEIVED);
    publisher->Publish(quote);
  }
  void RejectInquiry(const std::string& id) override {
    const auto& i = GetData(id);
    BondInquiry rejection(id,i.GetProduct(),i.GetSide(),i.GetQuantity(),i.GetPrice(),REJECTED);
    OnMessage(rejection);
  }
};
class InquiryQuoteConnector final : public Connector<BondInquiry> {
 public:
  explicit InquiryQuoteConnector(BondInquiryService& service) : service_(service) {}
  void Publish(BondInquiry& i) override {
    BondInquiry quoted(i.GetInquiryId(),i.GetProduct(),i.GetSide(),i.GetQuantity(),i.GetPrice(),QUOTED);
    service_.OnMessage(quoted);
    BondInquiry done(i.GetInquiryId(),i.GetProduct(),i.GetSide(),i.GetQuantity(),i.GetPrice(),DONE);
    service_.OnMessage(done);
  }
 private:
  BondInquiryService& service_;
};
inline std::string Serialize(const BondExecution& o) {
  return ProductKey(o)+","+o.GetOrderId()+","+(o.GetSide()==BID?"BUY":"SELL")+","+
      Fraction(o.GetPrice())+","+std::to_string(o.GetVisibleQuantity());
}
inline std::string Serialize(const BondStream& s) {
  const auto& b=s.GetBidOrder(); const auto& a=s.GetOfferOrder();
  return ProductKey(s)+","+Fraction(b.GetPrice())+","+Fraction(a.GetPrice())+","+
      std::to_string(b.GetVisibleQuantity())+","+std::to_string(b.GetHiddenQuantity())+","+
      std::to_string(a.GetVisibleQuantity())+","+std::to_string(a.GetHiddenQuantity());
}
inline std::string Serialize(const BondInquiry& i) {
  const char* states[]={"RECEIVED","QUOTED","DONE","REJECTED","CUSTOMER_REJECTED"};
  return i.GetInquiryId()+","+ProductKey(i)+","+(i.GetSide()==BUY?"BUY":"SELL")+","+
      std::to_string(i.GetQuantity())+","+Fraction(i.GetPrice())+","+states[i.GetState()];
}
inline std::string Serialize(const BondPosition& p) {
  auto copy=p;
  std::string row=ProductKey(p);
  for (std::string book : {"TRSY1","TRSY2","TRSY3"})
    row+=","+book+"="+std::to_string(copy.GetPosition(book));
  return row+",AGGREGATE="+std::to_string(copy.GetAggregatePosition());
}
inline std::string Serialize(const BondRisk& r) {
  std::ostringstream row;
  row<<std::setprecision(12)<<ProductKey(r)<<','<<r.GetPV01()<<','<<r.GetQuantity()
     <<','<<r.GetPV01()*r.GetQuantity();
  return row.str();
}
template<class V>
class HistoricalFileConnector final : public Connector<V> {
 public:
  explicit HistoricalFileConnector(const std::filesystem::path& path) : file_(path) {
    Require(bool(file_),"cannot open history: "+path.string());
  }
  void Publish(V& value) override { Write(Serialize(value)); }
  void Write(const std::string& row) {
    file_<<Timestamp()<<','<<row<<'\n';
    Require(bool(file_),"history write failed");
    ++count;
  }
  long count=0;
 private:
  std::ofstream file_;
};
template<class V>
class BondHistoricalDataService final : public Store<V,HistoricalDataService<V>> {
 public:
  explicit BondHistoricalDataService(Connector<V>& publisher) : publisher_(publisher) {}
  void PersistData(std::string, const V& value) override {
    auto copy=value;
    publisher_.Publish(copy);
  }
  void OnMessage(V& value) override { PersistData(ProductKey(value),value); }
 private:
  Connector<V>& publisher_;
};
}  // namespace treasury
#endif

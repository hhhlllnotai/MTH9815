#define TREASURY_TEST_BUILD
#include "../src/main.cpp"

namespace treasury {
struct Events : ServiceListener<BondPosition> {
  int adds = 0, updates = 0;
  void ProcessAdd(BondPosition&) override { ++adds; }
  void ProcessUpdate(BondPosition&) override { ++updates; }
  void ProcessRemove(BondPosition&) override {}
};

void CheckRules() {
  Require(Ticks("100-25+") == 25804, "plus notation");
  for (int i = 0; i < 256; ++i)
    Require(Ticks(Fraction(99 + i / 256.0)) == 99 * 256 + i, "tick conversion");
  for (auto invalid : {"99-320", "99-008", "99-00"}) {
    bool rejected = false;
    try { Ticks(invalid); } catch (const std::exception&) { rejected = true; }
    Require(rejected, "accepted invalid price");
  }
  auto& bond = Securities()[0].bond;
  BondPositionService positions;
  Events events;
  positions.AddListener(&events);
  positions.AddTrade({bond, "A", 99, "TRSY1", 5000000, BUY});
  positions.AddTrade({bond, "B", 100, "TRSY2", 7000000, SELL});
  auto& pos = positions.GetData(bond.GetProductId());
  Require(events.adds == 1 && events.updates == 1, "position event types");
  Require(pos.GetAggregatePosition() == -2000000, "net short");
  BondRiskService risk;
  risk.AddPosition(pos);
  Require(risk.GetBucketedRisk(Sectors()[0]).GetPV01() < 0, "short risk");
  Require(risk.GetBucketedRisk(Sectors()[1]).GetPV01() == 0, "bucket leakage");
  // Independent closed-form annuity and principal for the 2Y note.
  auto value = [](double yield) {
    double r = yield / 2;
    return (0.03375 / 2 * (1 - std::pow(1+r, -4)) / r +
            std::pow(1+r, -4)) * std::pow(1+r, 1.0/182);
  };
  Require(std::abs(UnitPv01(Securities()[0]) -
                   (value(.03479) - value(.03499))/2) < 1e-11, "2Y PV01");
  BondAlgoExecutionService algo;
  for (int half : {2, 1, 3, 4, 1}) {
    BondBook book(bond, {{100-half/256., 10000000, BID}},
                  {{100+half/256., 10000000, OFFER}});
    algo.ProcessBook(book);
  }
  Require(algo.executions == 2 && algo.GetData(bond.GetProductId()).GetOrder().GetPrice()
          == 100-1/256., "tight-spread alternation");
  Require(std::abs(algo.savings - 1171.875) < 1e-8, "cycle mean spread");
}
}  // namespace treasury
int main() {
  treasury::CheckRules();
  std::cout << "Unit tests passed\n";
}

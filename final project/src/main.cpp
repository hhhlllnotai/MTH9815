#include <csignal>
#include <deque>
#include "services.hpp"
#include "network.hpp"
namespace treasury {
BondPrice ParsePrice(const std::string& row) {
  auto f=Split(row); Require(f.size()==4,"price columns");
  return BondPrice(Lookup(f[1]).bond,Ticks(f[2])/256.0,Ticks(f[3])/256.0);
}
BondBook ParseBook(const std::string& row) {
  auto f=Split(row); Require(f.size()==22,"book columns");
  std::vector<Order> bids,asks;
  for(int i=0;i<5;++i) {
    long q=Integer(f[3+i*4]); long aq=Integer(f[5+i*4]);
    Require(q>0 && aq>0,"invalid depth quantity");
    bids.emplace_back(Ticks(f[2+i*4])/256.0,q,BID);
    asks.emplace_back(Ticks(f[4+i*4])/256.0,aq,OFFER);
  }
  return BondBook(Lookup(f[1]).bond,bids,asks);
}
BondTrade ParseTrade(const std::string& row) {
  auto f=Split(row); Require(f.size()==6,"trade columns");
  Require(f[5]=="BUY" || f[5]=="SELL","trade side");
  Require(Integer(f[4])>0 && (f[3]=="TRSY1" || f[3]=="TRSY2" || f[3]=="TRSY3"),"trade attributes");
  return BondTrade(Lookup(f[1]).bond,f[0],Ticks(f[2])/256.0,f[3],Integer(f[4]),f[5]=="BUY"?BUY:SELL);
}
BondInquiry ParseInquiry(const std::string& row) {
  auto f=Split(row); Require(f.size()==6 && f[5]=="RECEIVED","inquiry columns/state");
  Require((f[2]=="BUY" || f[2]=="SELL") && Integer(f[3])>0,"inquiry attributes");
  return BondInquiry(f[0],Lookup(f[1]).bond,f[2]=="BUY"?BUY:SELL,Integer(f[3]),Ticks(f[4])/256.0,RECEIVED);
}
void Generate(const std::filesystem::path& dir, long count) {
  Require(count>0,"positive update count required");
  std::filesystem::create_directories(dir);
  std::ofstream prices(dir/"prices.txt"),books(dir/"marketdata.txt"),
      trades(dir/"trades.txt"),inquiries(dir/"inquiries.txt");
  Require(prices && books && trades && inquiries,"cannot create input files");
  for(long i=0;i<count;++i) {
    int mid=MidTicks(i), half=SpreadTicks(i)/2;
    auto p=Fraction(mid/256.0), spread=Fraction((i%2?4:2)/256.0);
    for(const auto& s:Securities()) {
      const auto& id=s.bond.GetProductId();
      prices<<i<<','<<id<<','<<p<<','<<spread<<'\n';
      books<<i<<','<<id;
      for(int level=0;level<5;++level)
        books<<','<<Fraction((mid-half-level)/256.0)<<','<<(level+1)*10000000L
             <<','<<Fraction((mid+half+level)/256.0)<<','<<(level+1)*10000000L;
      books<<'\n';
    }
  }
  for(const auto& s:Securities()) for(int i=0;i<10;++i) {
    auto id=s.bond.GetProductId();
    trades<<"F"<<id<<i<<','<<id<<','<<(i%2?"100-000":"99-000")
          <<",TRSY"<<i%3+1<<','<<(i%5+1)*1000000L<<','<<(i%2?"SELL":"BUY")<<'\n';
    inquiries<<"I"<<id<<i<<','<<id<<','<<(i%2?"SELL":"BUY")<<','
             <<(i%5+1)*1000000L<<",0-000,RECEIVED\n";
  }
  Require(prices && books && trades && inquiries,"input write failed");
  std::cout<<"Generated "<<count*7<<" prices and books, 70 trades, 70 inquiries\n";
}
void Feed(const std::filesystem::path& dir,int port,int pause_ms) {
  auto send_file=[&](const char* name,int p) {
    FileFeedConnector file(dir/name); TcpTextConnector output(p);
    for(std::string row;file.Next(row);) output.Publish(row);
  };
  send_file("trades.txt",port+2);
  FileFeedConnector prices(dir/"prices.txt"),books(dir/"marketdata.txt");
  UdpTextConnector price_output(port),book_output(port+1);
  bool done=false;
  while(!done) {
    std::string pb,mb;
    for(int i=0;i<32;++i) {
      std::string p,m; bool a=prices.Next(p),b=books.Next(m);
      Require(a==b,"feed lengths differ");
      if(!a) { done=true; break; }
      auto pf=Split(p),mf=Split(m);
      Require(pf.size()>=2 && mf.size()>=2 && pf[0]==mf[0] && pf[1]==mf[1],"feed sequence mismatch");
      pb+=p+'\n'; mb+=m+'\n';
    }
    if(!pb.empty()) { price_output.Publish(pb); book_output.Publish(mb); }
    if(pause_ms) std::this_thread::sleep_for(std::chrono::milliseconds(pause_ms));
  }
  std::string end="END"; price_output.Publish(end); book_output.Publish(end);
  send_file("inquiries.txt",port+3);
}
void Sink(int port,bool udp,const std::filesystem::path& path,bool verbose) {
  std::ofstream output(path); Require(bool(output),"cannot create sink output");
  long count=0;
  auto print=[&](const std::string& row) {
    output<<row<<'\n';
    if(verbose || count<10) std::cout<<row<<'\n';
    ++count;
  };
  if(udp) {
    UdpReceiver receiver(port);
    while(true) {
      auto batch=receiver.Receive(); if(batch=="END") break;
      std::istringstream rows(batch);
      for(std::string row;std::getline(rows,row);) print(row);
    }
  } else {
    auto server=Bind(port,false);
    TcpReader reader(Socket(accept(server.get(),nullptr,nullptr)));
    for(std::string row;reader.Next(row);) print(row);
  }
  Require(bool(output),"sink write failed");
  std::cout<<"Received "<<count<<" records\n";
}
void Run(const std::filesystem::path& dir,int port) {
  std::filesystem::create_directories(dir);
  UdpReceiver prices_in(port),books_in(port+1);
  auto trades_server=Bind(port+2,false),inquiries_server=Bind(port+3,false);
  BondPricingService pricing; BondMarketDataService market;
  BondTradeBookingService booking; BondPositionService positions; BondRiskService risk;
  BondAlgoExecutionService algo_execution; BondExecutionService execution;
  BondAlgoStreamingService algo_streaming; BondStreamingService streaming;
  BondInquiryService inquiries; GUIService gui(dir/"gui.txt");
  SocketPublisher<BondExecution> execution_out(port+4,false);
  SocketPublisher<BondStream> stream_out(port+5,true);
  execution.publisher=&execution_out; streaming.publisher=&stream_out;
  InquiryQuoteConnector quotes(inquiries); inquiries.publisher=&quotes;
  HistoricalFileConnector<BondPosition> position_file(dir/"positions.txt");
  HistoricalFileConnector<BondRisk> risk_file(dir/"risk.txt");
  HistoricalFileConnector<BondExecution> execution_file(dir/"executions.txt");
  HistoricalFileConnector<BondStream> stream_file(dir/"streaming.txt");
  HistoricalFileConnector<BondInquiry> inquiry_file(dir/"allinquiries.txt");
  BondHistoricalDataService<BondPosition> position_history(position_file);
  BondHistoricalDataService<BondRisk> risk_history(risk_file);
  BondHistoricalDataService<BondExecution> execution_history(execution_file);
  BondHistoricalDataService<BondStream> stream_history(stream_file);
  BondHistoricalDataService<BondInquiry> inquiry_history(inquiry_file);
  Listener<BondTrade> trade_to_position([&](auto& t){ positions.AddTrade(t); });
  Listener<BondPosition> position_to_risk([&](auto& p){ risk.AddPosition(p); });
  Listener<BondPosition> persist_position([&](auto& p){ position_history.OnMessage(p); });
  Listener<BondRisk> persist_risk([&](auto& r){
    risk_history.OnMessage(r);
    for(const auto& sector:Sectors()) {
      const auto& bucket=risk.GetBucketedRisk(sector);
      risk_file.Write(sector.GetName()+",USD_PER_BP="+std::to_string(bucket.GetPV01()));
    }
  });
  Listener<BondExecution> persist_execution([&](auto& e){ execution_history.OnMessage(e); });
  Listener<BondStream> persist_stream([&](auto& s){ stream_history.OnMessage(s); });
  Listener<BondInquiry> persist_inquiry([&](auto& i){ inquiry_history.OnMessage(i); });
  std::deque<std::string> recent;
  long execution_trades=0;
  Listener<BondExecution> execution_to_trade([&](auto& e){
    recent.push_front(Timestamp()+","+Serialize(e));
    if (recent.size()>6) recent.pop_back();
    auto trade=BondTrade(e.GetProduct(),e.GetOrderId(),e.GetPrice(),
        "TRSY"+std::to_string(execution_trades++%3+1),e.GetVisibleQuantity(),
        e.GetSide()==BID?BUY:SELL);
    booking.BookTrade(trade);
  });
  Listener<BondBook> market_to_algo([&](auto& b){ algo_execution.ProcessBook(b); });
  Listener<AlgoExecution> algo_to_execution([&](auto& a){ execution.ExecuteOrder(a.GetOrder(),BROKERTEC); });
  Listener<BondPrice> price_to_algo([&](auto& p){ algo_streaming.ProcessPrice(p); });
  Listener<AlgoStream> algo_to_stream([&](auto& a){ streaming.PublishPrice(a.GetStream()); });
  // Publish one coherent snapshot after all seven instruments have updated.
  long frames = 0;
  Listener<BondPrice> display([&](auto&) {
    auto temporary = dir/"dashboard.tmp";
    std::ofstream snapshot(temporary);
    snapshot << ++frames << ',' << Timestamp() << ',' << execution_trades << '\n';
    for (const auto& security : Securities()) {
      const auto& id = security.bond.GetProductId();
      const auto& price = pricing.GetData(id);
      const auto& exposure = risk.GetData(id);
      double half = price.GetBidOfferSpread()/2;
      snapshot << security.tenor << ',' << id << ',' << Fraction(price.GetMid()-half)
               << ',' << Fraction(price.GetMid()) << ',' << Fraction(price.GetMid()+half)
               << ',' << std::lround(512*half) << ',' << exposure.GetQuantity()
               << ',' << exposure.GetQuantity()*exposure.GetPV01() << '\n';
    }
    for (const auto& row : recent) snapshot << row << '\n';
    snapshot.close();
    Require(bool(snapshot), "dashboard snapshot failed");
    std::filesystem::rename(temporary, dir/"dashboard.csv");
  });
  gui.AddListener(&display);
  Listener<BondPrice> price_to_gui([&](auto& p){
    gui.OnMessage(p);
  });
  Listener<BondInquiry> quote_request([&](auto& i){
    if(i.GetState()!=RECEIVED) return;
    auto& p=pricing.GetData(ProductKey(i));
    inquiries.SendQuote(i.GetInquiryId(),p.GetMid()+(i.GetSide()==BUY?1:-1)*p.GetBidOfferSpread()/2);
  });
  booking.AddListener(&trade_to_position);
  positions.AddListener(&persist_position); positions.AddListener(&position_to_risk);
  risk.AddListener(&persist_risk);
  market.AddListener(&market_to_algo); algo_execution.AddListener(&algo_to_execution);
  execution.AddListener(&persist_execution); execution.AddListener(&execution_to_trade);
  pricing.AddListener(&price_to_algo); pricing.AddListener(&price_to_gui);
  algo_streaming.AddListener(&algo_to_stream); streaming.AddListener(&persist_stream);
  // History must observe RECEIVED before the synchronous quote callback reenters.
  inquiries.AddListener(&persist_inquiry); inquiries.AddListener(&quote_request);
  algo_streaming.positions=&positions; algo_streaming.market=&market;
  algo_streaming.fill=[&](const auto& t){booking.BookTrade(t);};
  InboundConnector<BondTrade> trade_input(booking,ParseTrade);
  InboundConnector<BondPrice> price_input(pricing,ParsePrice);
  InboundConnector<BondBook> book_input(market,ParseBook);
  InboundConnector<BondInquiry> inquiry_input(inquiries,ParseInquiry);
  std::cout<<"READY\n"<<std::flush;
  TcpReader trade_reader(Socket(accept(trades_server.get(),nullptr,nullptr)));
  long trade_count=0;
  for(std::string row;trade_reader.Next(row);) { trade_input.Subscribe(row); ++trade_count; }
  long update_count=0;
  std::unordered_map<std::string,long> sequences;
  while(true) {
    auto p=prices_in.Receive(),b=books_in.Receive();
    if(p=="END" || b=="END") { Require(p==b,"mismatched end markers"); break; }
    auto ps=Split(p,'\n'),bs=Split(b,'\n'); Require(ps.size()==bs.size(),"batch count mismatch");
    for(size_t i=0;i<ps.size();++i) {
      auto pf=Split(ps[i]),bf=Split(bs[i]);
      Require(pf.size()==4 && bf.size()==22 && pf[0]==bf[0] && pf[1]==bf[1],"unpaired input");
      Require(Integer(pf[0])==sequences[pf[1]]++,"per-security sequence mismatch");
      Require(Ticks(pf[2])*2==Ticks(bf[2])+Ticks(bf[4]),"mid disagreement");
      book_input.Subscribe(bs[i]); price_input.Subscribe(ps[i]); ++update_count;
    }
  }
  TcpReader inquiry_reader(Socket(accept(inquiries_server.get(),nullptr,nullptr)));
  long inquiry_count=0;
  for(std::string row;inquiry_reader.Next(row);) { inquiry_input.Subscribe(row); ++inquiry_count; }
  stream_out.Finish();
  std::ofstream summary(dir/"summary.json");
  summary<<std::setprecision(12)<<"{\n  \"updates\": "<<update_count
    <<",\n  \"file_trades\": "<<trade_count<<",\n  \"inquiries\": "<<inquiry_count
    <<",\n  \"inquiry_transitions\": "<<inquiry_file.count
    <<",\n  \"executions\": "<<algo_execution.executions
    <<",\n  \"execution_trades\": "<<execution_trades
    <<",\n  \"streams\": "<<stream_file.count
    <<",\n  \"stream_fills\": "<<algo_streaming.fills
    <<",\n  \"inventory_reduced_notional\": "<<algo_streaming.reduced_notional
    <<",\n  \"hedge_cost_saving_usd\": "<<algo_execution.savings
    <<",\n  \"stream_execution_improvement_usd\": "<<algo_streaming.quote_improvement
    <<",\n  \"gui_updates\": "<<gui.count()<<"\n}\n";
  std::cout<<"Completed "<<update_count<<" paired updates\n";
}
}  // namespace treasury
#ifndef TREASURY_TEST_BUILD
int main(int argc,char** argv) {
  std::signal(SIGPIPE,SIG_IGN);
  try {
    treasury::Require(argc>=2,"usage: treasury generate DIR COUNT | feed DIR PORT PAUSE_MS | run DIR PORT | sink-tcp/sink-udp PORT FILE [verbose]");
    std::string mode=argv[1];
    if(mode=="generate" && argc==4) treasury::Generate(argv[2],treasury::Integer(argv[3]));
    else if(mode=="feed" && argc==5) treasury::Feed(argv[2],std::stoi(argv[3]),std::stoi(argv[4]));
    else if(mode=="run" && argc==4) treasury::Run(argv[2],std::stoi(argv[3]));
    else if((mode=="sink-tcp" || mode=="sink-udp") && argc>=4)
      treasury::Sink(std::stoi(argv[2]),mode=="sink-udp",argv[3],argc==5);
    else throw std::runtime_error("invalid command or arguments");
  } catch(const std::exception& e) { std::cerr<<"ERROR: "<<e.what()<<'\n'; return 1; }
}
#endif

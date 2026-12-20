#ifndef TREASURY_NETWORK_HPP_
#define TREASURY_NETWORK_HPP_
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include "common.hpp"
namespace treasury {
class Socket {
 public:
  explicit Socket(int fd) : fd_(fd) { Require(fd>=0,"socket: "+std::string(std::strerror(errno))); }
  ~Socket() { if(fd_>=0) close(fd_); }
  Socket(const Socket&)=delete;
  Socket& operator=(const Socket&)=delete;
  Socket(Socket&& other) noexcept : fd_(std::exchange(other.fd_,-1)) {}
  int get() const { return fd_; }
 private:
  int fd_;
};
inline sockaddr_in Address(int port) {
  Require(port>1024 && port<65536,"invalid port");
  sockaddr_in addr{};
  addr.sin_family=AF_INET; addr.sin_port=htons(port);
  addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
  return addr;
}
inline Socket Bind(int port, bool udp) {
  Socket socket(::socket(AF_INET,udp?SOCK_DGRAM:SOCK_STREAM,0));
  int yes=1;
  setsockopt(socket.get(),SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
  auto addr=Address(port);
  Require(::bind(socket.get(),reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0,
          "bind "+std::to_string(port)+": "+std::strerror(errno));
  timeval timeout{120,0};
  setsockopt(socket.get(),SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
  if (!udp) Require(listen(socket.get(),4)==0,"listen failed");
  return socket;
}
inline Socket Connect(int port) {
  Socket socket(::socket(AF_INET,SOCK_STREAM,0));
  auto addr=Address(port);
  for(int i=0;i<300;++i) {
    if(connect(socket.get(),reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0) return socket;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  throw std::runtime_error("TCP connect timed out");
}
inline void SendAll(int fd, const std::string& bytes) {
  size_t offset=0;
  while(offset<bytes.size()) {
    auto n=send(fd,bytes.data()+offset,bytes.size()-offset,0);
    if(n<0 && errno==EINTR) continue;
    Require(n>0,"TCP send failed"); offset+=n;
  }
}
class TcpReader {
 public:
  explicit TcpReader(Socket socket) : socket_(std::move(socket)) {}
  bool Next(std::string& line) {
    while(true) {
      auto end=buffer_.find('\n');
      if(end!=std::string::npos) {
        line=buffer_.substr(0,end); buffer_.erase(0,end+1); return true;
      }
      char bytes[16384];
      auto n=recv(socket_.get(),bytes,sizeof(bytes),0);
      if(n<0 && errno==EINTR) continue;
      Require(n>=0,"TCP receive failed");
      if(n==0) { Require(buffer_.empty(),"truncated TCP record"); return false; }
      buffer_.append(bytes,n);
      Require(buffer_.size()<65536,"TCP frame too large");
    }
  }
 private:
  Socket socket_;
  std::string buffer_;
};
// Sequenced, acknowledged UDP batches. Resend duplicates are ACKed and suppressed.
// This retains real UDP transport while making the required replay loss-detectable.
class UdpSender {
 public:
  explicit UdpSender(int port) : socket_(::socket(AF_INET,SOCK_DGRAM,0)),addr_(Address(port)) {
    timeval timeout{0,200000};
    setsockopt(socket_.get(),SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
  }
  void Send(const std::string& payload) {
    std::string packet=std::to_string(sequence_)+"\n"+payload;
    Require(packet.size()<60000,"UDP batch too large");
    for(int attempt=0;attempt<300;++attempt) {
      auto n=sendto(socket_.get(),packet.data(),packet.size(),0,
                   reinterpret_cast<sockaddr*>(&addr_),sizeof(addr_));
      Require(n==static_cast<ssize_t>(packet.size()),"UDP send failed");
      char ack[64]; sockaddr_in peer{}; socklen_t len=sizeof(peer);
      n=recvfrom(socket_.get(),ack,sizeof(ack),0,reinterpret_cast<sockaddr*>(&peer),&len);
      if(n>0 && peer.sin_port==addr_.sin_port && peer.sin_addr.s_addr==addr_.sin_addr.s_addr &&
         std::string(ack,n)==std::to_string(sequence_)) { ++sequence_; return; }
    }
    throw std::runtime_error("UDP acknowledgement timed out");
  }
 private:
  Socket socket_;
  sockaddr_in addr_;
  long sequence_=0;
};
class UdpReceiver {
 public:
  explicit UdpReceiver(int port) : socket_(Bind(port,true)) {}
  std::string Receive() {
    while(true) {
      char bytes[65536]; sockaddr_in peer{}; socklen_t len=sizeof(peer);
      auto n=recvfrom(socket_.get(),bytes,sizeof(bytes),0,reinterpret_cast<sockaddr*>(&peer),&len);
      if(n<0 && errno==EINTR) continue;
      Require(n>0,"UDP receive timed out");
      std::string packet(bytes,n);
      auto end=packet.find('\n'); Require(end!=std::string::npos,"bad UDP frame");
      long seq=Integer(packet.substr(0,end));
      Require(seq<=sequence_,"UDP sequence gap");
      auto ack=std::to_string(seq);
      Require(sendto(socket_.get(),ack.data(),ack.size(),0,
          reinterpret_cast<sockaddr*>(&peer),len)==static_cast<ssize_t>(ack.size()),"UDP ACK failed");
      if(seq<sequence_) continue;
      ++sequence_;
      return packet.substr(end+1);
    }
  }
 private:
  Socket socket_;
  long sequence_=0;
};
class FileFeedConnector final : public Connector<std::string> {
 public:
  explicit FileFeedConnector(const std::filesystem::path& path) : file_(path) {
    Require(bool(file_),"cannot read "+path.string());
  }
  void Publish(std::string&) override {}
  bool Next(std::string& line) { return bool(std::getline(file_,line)); }
 private:
  std::ifstream file_;
};
class TcpTextConnector final : public Connector<std::string> {
 public:
  explicit TcpTextConnector(int port) : socket_(Connect(port)) {}
  void Publish(std::string& line) override { SendAll(socket_.get(),line+"\n"); }
 private:
  Socket socket_;
};
class UdpTextConnector final : public Connector<std::string> {
 public:
  explicit UdpTextConnector(int port) : sender_(port) {}
  void Publish(std::string& batch) override { sender_.Send(batch); }
 private:
  UdpSender sender_;
};
template<class V>
class SocketPublisher final : public Connector<V> {
 public:
  SocketPublisher(int port, bool udp) : udp_(udp) {
    if(udp) datagrams_=std::make_unique<UdpSender>(port);
    else tcp_=std::make_unique<Socket>(Connect(port));
  }
  void Publish(V& value) override {
    auto row=Timestamp()+","+Serialize(value)+"\n";
    if(!udp_) SendAll(tcp_->get(),row);
    else {
      batch_+=row;
      if(++buffered_==64) Flush();
    }
  }
  void Flush() {
    if(!batch_.empty()) { datagrams_->Send(batch_); batch_.clear(); buffered_=0; }
  }
  void Finish() { if(udp_) { Flush(); datagrams_->Send("END"); } }
 private:
  bool udp_;
  std::unique_ptr<Socket> tcp_;
  std::unique_ptr<UdpSender> datagrams_;
  std::string batch_;
  int buffered_=0;
};
template<class V>
class InboundConnector final : public Connector<std::string> {
 public:
  InboundConnector(Service<std::string,V>& service,
                   std::function<V(const std::string&)> parse)
      : service_(service),parse_(std::move(parse)) {}
  void Publish(std::string&) override {}
  void Subscribe(const std::string& row) {
    auto value=parse_(row);
    service_.OnMessage(value);
  }
 private:
  Service<std::string,V>& service_;
  std::function<V(const std::string&)> parse_;
};
}  // namespace treasury
#endif

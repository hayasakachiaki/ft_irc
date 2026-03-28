#include "../inc/Client.hpp"

Client::Client(void)
    : Fd(-1),
      IPadd(""),
      registered(false),
      logined(false),
      nickname(""),
      username(""),
      inbuf(""),
      outbuf("")
{}

int Client::GetFd(void) {
    return this->Fd;
}

void Client::SetFd(int fd) {
    this->Fd = fd; 
}

void Client::setIpAdd(std::string ipadd) {
    this->IPadd = ipadd; 
}

std::string Client::getIpAdd(void) const {
    return this->IPadd;
}

bool Client::getRegistered(void) {
    return this->registered;
}

void Client::setRegistered(bool Registered) {
    this->registered = Registered;
}

std::string Client::GetNick(void) const {
    return this->nickname;
}

std::string Client::GetNickName(void) const {
    return this->nickname;
}

void Client::SetNick(std::string nickname) {
    this->nickname = nickname;
}

std::string Client::GetUser(void) const {
    return this->username;
}

void Client::SetUser(std::string username) {
    this->username = username;
}

bool Client::getLogedIn(void) {
    return this->logined;
}

void Client::setLogedIn(bool LogedIn) {
    this->logined = LogedIn;
}

bool Client::GetInvitedChannel(std::string &ChName) {
	for (size_t i = 0; i < this->ChannelsInvite.size(); i++){
		if (this->ChannelsInvite[i] == ChName)
			return true;
	}
	return false;
}

void Client::appendInbuf(const std::string& chunk) {
    this->inbuf += chunk;
}

std::string& Client::getInbufRef(void) {
    return this->inbuf;
}

bool Client::hasOutbuf(void) const {
    return !this->outbuf.empty();
}

const std::string& Client::getOutbuf(void) const {
    return this->outbuf;
}

void Client::appendOutbuf(const std::string& data) {
    this->outbuf += data;
}

void Client::consumeOutbuf(size_t n) {
    if (n >= this->outbuf.size())
        this->outbuf.clear();
    else
        this->outbuf.erase(0, n);
}

void Client::AddChannelInvited(std::string &chname) {
	this->ChannelsInvite.push_back(chname);
}

void Client::RmChannelInvited(std::string &chname) {
	for (size_t i = 0; i < this->ChannelsInvite.size(); i++){
		if (this->ChannelsInvite[i] == chname)
			{this->ChannelsInvite.erase(this->ChannelsInvite.begin() + i); return;}
	}
}

#ifndef CLIENT_HPP
# define CLIENT_HPP

#include <iostream>
#include <vector>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <poll.h>
#include <csignal>

class Client {
    private:
        int Fd;
        std::string IPadd;
        bool registered;
        bool logined;
        std::string nickname;
        std::string username;
        std::string inbuf;
        std::string outbuf;
	    std::vector<std::string> ChannelsInvite;
    public:
        Client(void);
        int GetFd(void);
        void SetFd(int fd);
        void setIpAdd(std::string ipadd);
        std::string getIpAdd(void) const;
        bool getRegistered(void);
        void setRegistered(bool Registered);
        bool getLogedIn(void);
        void setLogedIn(bool LogedIn);
        std::string GetNick(void) const;
        std::string GetNickName(void) const;
        void SetNick(std::string nick);
        std::string GetUser(void) const;
        void SetUser(std::string user);
        bool GetInvitedChannel(std::string &ChName);
        void appendInbuf(const std::string& chunk);
        std::string& getInbufRef(void);
        bool hasOutbuf(void) const;
        const std::string& getOutbuf(void) const;
        void appendOutbuf(const std::string& data);
        void consumeOutbuf(size_t n);
        void AddChannelInvited(std::string &chname);
        void RmChannelInvited(std::string &chname);
};  

#endif

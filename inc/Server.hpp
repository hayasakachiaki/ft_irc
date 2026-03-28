#ifndef  SERVER_HPP
# define SERVER_HPP

#include <iostream>
#include <vector>
#include <sstream>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <csignal>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <ctime>
#include <string>
#include <cctype>
#include <cerrno>
#include "Client.hpp"
#include "Channel.hpp"
#include "replies.hpp"

class Client;
class Channel;

class Server {
    private:
        int Port;
	    int SerSocketFd;
	    static bool Signal;
        std::string Password;
	    std::vector<Client> clients;
		std::vector<Channel> channels;
	    std::vector<struct pollfd> fds;
        void buildPollList(void);
    public:
        Server(){SerSocketFd = -1;};
        void ServerInit(int port, std::string pass);
	    void SerSocket();
	    void AcceptNewClient();
	    void ReceiveNewData(int fd);
	    static void SignalHandler(int signum);
        Client *GetClient(int fd);
        Client *GetClientByNick(const std::string &nick);
        std::string makePrefix(const Client &c) const;
		Channel *GetChannel(std::string name);
	    void CloseFds();
        void queueResponse(int fd, const std::string &msg);
        void FlushOutbuf(int fd);
        bool ExtractLine(std::string& inbuf, std::string& line);
        bool disconnectClient(int fd);
        void quitClient(int fd, const std::string &reason);
		void _sendResponse(std::string res, int fd);
		void senderror(int code, std::string clientname, int fd, std::string msg);
		void senderror(int code, std::string clientname, std::string channelname, int fd, std::string msg);
		std::vector<std::string> cmd_split(std::string& str);
		void client_auth(int fd, std::string cmd);
		void set_user(int fd, std::string cmd);
		void set_nick(int fd, std::string cmd);
		bool is_special(char c);
		bool is_vaildNick(std::string& nickname);
		bool nickNameInUse(std::string& nickname);
		bool SplitJoin(std::vector<std::pair<std::string, std::string> > &token, std::string cmd, int fd);
		void JOIN(int fd, std::string cmd);
		void PRIVMSG(int fd, std::string cmd);
		void NotExistCh(std::vector<std::pair<std::string, std::string> >&token, int i, int fd);
		void ExistCh(std::vector<std::pair<std::string, std::string> > &token, int i, int j, int fd);
		int SearchForClients(std::string nickname);
		void FindPM(std::string cmd, std::string tofind, std::string &str);
		std::string SplitCmdPM(std::string &cmd, std::vector<std::string> &tmp);
		std::string SplitCmdPrivmsg(std::string cmd, std::vector<std::string> &tmp);
		void	CheckForChannels_Clients(std::vector<std::string> &tmp, int fd);
		void KICK(int fd, std::string cmd);
		void QUIT(int fd, std::string cmd);
		std::string SplitCmdKick(std::string cmd, std::vector<std::string> &tmp, std::string &user, int fd);
		bool noregistered(int fd);
		void INVITE(int &fd, std::string &cmd);
        std::string tTopic(void);
        std::string gettopic(std::string &input);
        int getpos(std::string &cmd);
        void TOPIC(std::string &cmd, int &fd);
        std::string mode_toAppend(std::string chain, char opera, char mode);
        void getCmdArgs(std::string cmd,std::string& name, std::string& modeset ,std::string &params);
        std::vector<std::string> splitParams(std::string params);
        bool isvalid_limit(std::string& limit);
        std::string channel_limit(std::vector<std::string> tokens, Channel *channel, size_t &pos, char opera, int fd, std::string chain, std::string& arguments);
        std::string operator_privilege(std::vector<std::string> tokens, Channel *channel, size_t &pos, int fd, char opera, std::string chain, std::string& arguments);
        std::string password_mode(std::vector<std::string> tokens, Channel *channel, size_t &pos, char opera, int fd, std::string chain, std::string &arguments);
        std::string invite_only(Channel *channel, char opera, std::string chain);
        std::string topic_restriction(Channel *channel, char opera, std::string chain);
        void MODE(int fd, std::string& cmd);
};

#endif

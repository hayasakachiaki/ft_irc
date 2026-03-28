#ifndef CHANNEL_HPP
# define CHANNEL_HPP

#include <iostream>
#include <string>
#include <vector>
class Server;


class Channel {
    private:
        int invit_only;
	    int topic;
	    int key;
	    int limit;
	    bool topic_restriction;
	    std::string name;
	    std::string time_creation;
	    std::string password;
	    std::string created_at;
	    std::string topic_name;
	    std::vector<int> clients;
	    std::vector<int> admins;
	    std::vector<std::pair<char, bool> > modes;
    public:
        Channel(void);
        void SetInvitOnly(int invit_only);
        void SetTopic(int topic);
        void SetKey(int key);
        void SetLimit(int limit);
        void SetTopicName(std::string topic_name);
        void SetPassword(std::string password);
        void SetName(std::string name);
        void SetTime(std::string time);
        void set_topicRestriction(bool value);
        void setModeAtindex(size_t index, bool mode);
        void set_createiontime();
        int GetInviteOnly();
        int GetTopic();
        int GetKey();
        int GetLimit();
        int GetClientsNumber();
        int GetAdminsNumber() const;
        int GetFirstClientFd() const;
        bool Gettopic_restriction() const;
        bool getModeAtindex(size_t index);
        bool clientInChannel(int fd) const;
        std::string GetTopicName();
        std::string GetPassword();
        std::string GetName();
        std::string GetTime();
        std::string get_creationtime();
        std::string getModes();
        std::string clientChannel_list(Server &server) const;
        bool get_client(int fd) const;
        bool get_admin(int fd) const;
        void add_client(int fd);
        void add_admin(int fd);
        void remove_client(int fd);
        void remove_admin(int fd);
        bool change_clientToAdmin(int fd);
        bool change_adminToClient(int fd);
        void sendTo_all(Server &server, const std::string &rpl1);
        void sendTo_all(Server &server, const std::string &rpl1, int fd);
};

#endif

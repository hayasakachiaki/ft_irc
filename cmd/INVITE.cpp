#include "../inc/Server.hpp"

void Server::INVITE(int &fd, std::string &cmd) {
    std::vector<std::string> scmd = this->cmd_split(cmd);
    if (scmd.size() < 3) {
        senderror(461, GetClient(fd)->GetNick(), fd, " :Not enough parameters\r\n"); 
        return;
    }
    std::string channelname = scmd[2].substr(1);
    if (scmd[2][0] != '#' || !this->GetChannel(channelname)) {
        senderror(403, GetClient(fd)->GetNick(), fd, " :No such channel\r\n"); 
        return;
    }
    if (!GetChannel(channelname)->get_client(fd) && !GetChannel(channelname)->get_admin(fd)) {
        senderror(412, GetClient(fd)->GetNick(), fd, " :No such channel\r\n"); 
        return;
    }
    Client *target = this->GetClientByNick(scmd[1]);
    if (target && GetChannel(channelname)->clientInChannel(target->GetFd())) {
        senderror(443, GetClient(fd)->GetNick(), fd, " :is already on channel\r\n"); 
        return;
    }
    if (!target) {
        senderror(401, scmd[1], fd, " :No such nick\r\n");
        return ;
    }
    if (GetChannel(channelname)->GetInviteOnly() && !GetChannel(channelname)->get_admin(fd)) 
    {
        senderror(482, GetClient(fd)->GetNick(), scmd[1], fd, " :You're not channel operator\r\n");
        return;
    }
    if (GetChannel(channelname)->GetLimit() && GetChannel(channelname)->GetClientsNumber() >= GetChannel(channelname)->GetLimit()) {
            senderror(473, GetClient(fd)->GetNick(), channelname, fd, " :Cannot invit to channel (+i)\r\n");
            return;
    }
    target->AddChannelInvited(channelname);
    std::string rep1 = ": 341 " + GetClient(fd)->GetNick() + " " + target->GetNick() + " " + scmd[2] + "\r\n";
    this->_sendResponse(rep1, fd);
	std::string rep2 = ":" + makePrefix(*GetClient(fd)) + " INVITE " + target->GetNick() + " " + scmd[2] + "\r\n";
	this->_sendResponse(rep2, target->GetFd());
    
}

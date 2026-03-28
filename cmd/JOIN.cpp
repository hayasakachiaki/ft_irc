#include "../inc/Server.hpp"

static bool is_valid_channel_name(const std::string &name) {
    if (name.empty())
        return false;
    for (size_t i = 0; i < name.size(); i++) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (c <= 0x20 || c == 0x7f || c == ',' || c == ':')
            return false;
    }
    return true;
}

bool Server::SplitJoin(std::vector<std::pair<std::string, std::string> > &token, std::string cmd, int fd) {
    std::vector<std::string> tmp;
    std::string ChStr, PassStr, buff;
    std::istringstream iss(cmd);

    while (iss >> cmd)
        tmp.push_back(cmd);
    if (tmp.size() < 2) {
        token.clear();
        return false;
    }
    tmp.erase(tmp.begin());
    ChStr = tmp[0];
    tmp.erase(tmp.begin());
    if (!tmp.empty()) {
        PassStr = tmp[0];
        tmp.clear();
    }
    for (size_t i = 0; i < ChStr.size(); i++) {
        if (ChStr[i] == ',') {
            token.push_back(std::make_pair(buff, ""));
            buff.clear();
        }
        else
            buff += ChStr[i];
    }
    token.push_back(std::make_pair(buff, ""));
    if (!PassStr.empty()) {
        size_t j = 0;
        buff.clear();
        for (size_t i = 0; i < PassStr.size(); i++) {
            if (PassStr[i] == ',') {
                token[j].second = buff;
                buff.clear();
                j++;
            }
            else
                buff += PassStr[i];
        }
        token[j].second = buff;
    }
    for (size_t i = 0; i < token.size(); i++) {
        if (token[i].first.empty())
            token.erase(token.begin() + i--);
    }
    for (size_t i = 0; i < token.size(); i++) {
        if (*(token[i].first.begin()) != '#') {
            this->senderror(476, this->GetClient(fd)->GetNick(), this->GetClient(fd)->GetFd(), " :Invalid channel name\r\n");
            token.erase(token.begin() + i--);
        }
        else {
            token[i].first.erase(token[i].first.begin());
            if (!is_valid_channel_name(token[i].first)) {
                this->senderror(476, this->GetClient(fd)->GetNick(), this->GetClient(fd)->GetFd(), " :Invalid channel name\r\n");
                token.erase(token.begin() + i--);
            }
        }
    }
    return true;
}

int Server::SearchForClients(std::string nickname) {
    int count = 0;
    Client *cli = this->GetClientByNick(nickname);
    if (!cli)
        return 0;
    for (size_t i = 0; i < this->channels.size(); i++) {
        if (this->channels[i].clientInChannel(cli->GetFd()))
            count++;
    }
    return count;
}

bool IsInvited(Client *cli, std::string ChName, int flag) {
    if (cli->GetInvitedChannel(ChName)) {
        if (flag == 1)
            cli->RmChannelInvited(ChName);
        return true;
    }
    return false;
}

static void trim_ws(std::string &s) {
    while (!s.empty() && (s[0] == ' ' || s[0] == '\t' || s[0] == '\v'))
        s.erase(s.begin());
    while (!s.empty() && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\v'))
        s.erase(s.size() - 1, 1);
}

void Server::ExistCh(std::vector<std::pair<std::string, std::string> > &token, int i, int j, int fd) {
    if (this->channels[j].clientInChannel(fd))
        return ;
    if (this->SearchForClients(this->GetClient(fd)->GetNick()) >= 10) {
            this->senderror(405, this->GetClient(fd)->GetNick(), this->GetClient(fd)->GetFd(), " :You have joined too many channels\r\n");
            return;
    }
    trim_ws(token[i].second);
    if (this->channels[j].getModeAtindex(2)) {
        if (token[i].second.empty() || this->channels[j].GetPassword() != token[i].second) {
            if (!IsInvited(GetClient(fd), token[i].first, 0)) {
                senderror(475, GetClient(fd)->GetNick(), "#" + token[i].first, GetClient(fd)->GetFd(), " :Cannot join channel (+k) - bad key\r\n");
                return;
            }
        }
    }
	if (this->channels[j].GetInviteOnly()) {
		if (!IsInvited(GetClient(fd), token[i].first, 1)) {   
                senderror(473, GetClient(fd)->GetNick(), "#" + token[i].first, GetClient(fd)->GetFd(), " :Cannot join channel (+i)\r\n");
                return;
            }
	}
	if (this->channels[j].getModeAtindex(4) && this->channels[j].GetLimit() && this->channels[j].GetClientsNumber() >= this->channels[j].GetLimit()) {
            senderror(471, GetClient(fd)->GetNick(), "#" + token[i].first, GetClient(fd)->GetFd(), " :Cannot join channel (+l)\r\n");
            return;
	}
	// add the client to the channel
	this->channels[j].add_client(fd);
    std::string prefix = makePrefix(*GetClient(fd));
    std::string joinMsg = ":" + prefix + " JOIN #" + token[i].first + "\r\n";
	if(channels[j].GetTopicName().empty())
		_sendResponse(joinMsg + \
			RPL_NAMREPLY(GetClient(fd)->GetNick(),channels[j].GetName(),channels[j].clientChannel_list(*this)) + \
			RPL_ENDOFNAMES(GetClient(fd)->GetNick(),channels[j].GetName()),fd);
	else
		_sendResponse(joinMsg + \
			RPL_TOPICIS(GetClient(fd)->GetNick(),channels[j].GetName(),channels[j].GetTopicName()) + \
			RPL_NAMREPLY(GetClient(fd)->GetNick(),channels[j].GetName(),channels[j].clientChannel_list(*this)) + \
			RPL_ENDOFNAMES(GetClient(fd)->GetNick(),channels[j].GetName()),fd);
    channels[j].sendTo_all(*this, joinMsg, fd);
}

void Server::NotExistCh(std::vector<std::pair<std::string, std::string> >&token, int i, int fd)
{
	if (SearchForClients(GetClient(fd)->GetNick()) >= 10)//ERR_TOOMANYCHANNELS (405) // if the client is already in 10 channels
		{senderror(405, GetClient(fd)->GetNick(), GetClient(fd)->GetFd(), " :You have joined too many channels\r\n"); return;}
	Channel newChannel;
	newChannel.SetName(token[i].first);
	newChannel.add_admin(fd);
	newChannel.set_createiontime();
	this->channels.push_back(newChannel);
	// notifiy thet the client joined the channel
    std::string prefix = makePrefix(*GetClient(fd));
    std::string joinMsg = ":" + prefix + " JOIN #" + newChannel.GetName() + "\r\n";
    _sendResponse(joinMsg + \
        RPL_NAMREPLY(GetClient(fd)->GetNick(),newChannel.GetName(),newChannel.clientChannel_list(*this)) + \
        RPL_ENDOFNAMES(GetClient(fd)->GetNick(),newChannel.GetName()),fd);
}

void Server::JOIN(int fd, std::string cmd) {
    std::vector<std::pair<std::string, std::string> > token;
    if (!this->SplitJoin(token, cmd, fd)) {
        this->senderror(461, GetClient(fd)->GetNick(), GetClient(fd)->GetFd(), " :Not enough parameters\r\n");
        return;
    }
    if (token.size() > 10) {
	    senderror(407, GetClient(fd)->GetNick(), GetClient(fd)->GetFd(), " :Too many channels\r\n");
        return;
    }
    for (size_t i = 0; i < token.size(); i++){
		bool flag = false;
		for (size_t j = 0; j < this->channels.size(); j++){
			if (this->channels[j].GetName() == token[i].first){
				this->ExistCh(token, i, j, fd);
				flag = true;
                break;
			}
		}
		if (!flag)
			this->NotExistCh(token, i, fd);
	}
}

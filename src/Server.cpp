#include "../inc/Server.hpp"

bool Server::Signal = false;

void Server::SignalHandler(int sig) {
    (void)sig;
    std::cout << "Signal Received!" << std::endl;
    Server::Signal = true;
}

void Server::CloseFds(void) {
    while (!this->clients.empty()) {
        int fd = this->clients[0].GetFd();
        quitClient(fd, "Server shutting down");
    }
    if (this->SerSocketFd != -1) {
        std::cout << "Server <" << this->SerSocketFd << "> Disconnect" << std::endl;
        close(this->SerSocketFd);
    }
}

Client *Server::GetClient(int fd) {
    for (size_t i = 0; i < this->clients.size(); i++) {
        if (this->clients[i].GetFd() == fd)
            return &this->clients[i];
    }
    return NULL;
}

Client *Server::GetClientByNick(const std::string &nick) {
    for (size_t i = 0; i < this->clients.size(); i++) {
        if (this->clients[i].GetNick() == nick)
            return &this->clients[i];
    }
    return NULL;
}

std::string Server::makePrefix(const Client &c) const {
    std::string host = c.getIpAdd();
    if (host.empty())
        host = "localhost";
    return c.GetNick() + "!" + c.GetUser() + "@" + host;
}

Channel *Server::GetChannel(std::string name) {
	for (size_t i = 0; i < this->channels.size(); i++){
		if (this->channels[i].GetName() == name)
			return &channels[i];
	}
	return NULL;
}

void Server::buildPollList(void) {
    this->fds.clear();
    struct pollfd p;

    p.fd = this->SerSocketFd;
    p.events = POLLIN;
    p.revents = 0;
    this->fds.push_back(p);

    for (size_t i = 0; i < this->clients.size(); i++) {
        p.fd = this->clients[i].GetFd();
        p.events = POLLIN;
        if (this->clients[i].hasOutbuf())
            p.events |= POLLOUT;
        p.revents = 0;
        this->fds.push_back(p);
    }
}

void Server::queueResponse(int fd, const std::string &msg) {
    Client *cli = this->GetClient(fd);
    if (!cli)
        return;
    cli->appendOutbuf(msg);
}

void Server::quitClient(int fd, const std::string &reason) {
    Client *cli = this->GetClient(fd);
    if (!cli) {
        disconnectClient(fd);
        return;
    }
    std::cout << "Client <" << fd << "> Disconnected" << std::endl;
    std::string msg = ":" + makePrefix(*cli) + " QUIT :" + reason + "\r\n";
    for (size_t i = 0; i < this->channels.size(); i++) {
        if (this->channels[i].clientInChannel(fd))
            this->channels[i].sendTo_all(*this, msg, fd);
    }
    disconnectClient(fd);
}

void Server::_sendResponse(std::string res, int fd) {
    this->queueResponse(fd, res);
}

void Server::senderror(int code, std::string clientname, int fd, std::string msg)
{
	std::stringstream ss;
	ss << ":localhost " << code << " " << clientname << msg;
	std::string resp = ss.str();
    this->queueResponse(fd, resp);
}

void Server::senderror(int code, std::string clientname, std::string channelname, int fd, std::string msg)
{
	std::stringstream ss;
	ss << ":localhost " << code << " " << clientname << " " << channelname << msg;
	std::string resp = ss.str();
    this->queueResponse(fd, resp);
}

std::vector<std::string> Server::cmd_split(std::string& str) {
    std::vector<std::string> vec;
    std::istringstream stm(str);
    std::string token;

    while (stm >> token) {
        vec.push_back(token);
        token.clear();
    }
    return vec;
}

bool Server::noregistered(int fd) {
    Client *cli = this->GetClient(fd);
    if (!cli->getRegistered() || !cli->getLogedIn() || cli->GetUser().empty() || cli->GetNick().empty())
        return false;
    return true;
}

bool Server::ExtractLine(std::string& inbuf, std::string& line) {
    size_t pos = inbuf.find("\r\n");
    if (pos == std::string::npos)
        return false;
    line = inbuf.substr(0, pos);
    inbuf.erase(0, pos + 2);
    return true;
}

void Server::ReceiveNewData(int fd) {
    Client *cli = this->GetClient(fd);
    if (!cli)
        return;
    char buff[1024];
    ssize_t bytes;

    memset(buff, 0, sizeof(buff));
    bytes = recv(fd, buff, sizeof(buff), 0);
    if (bytes > 0) {
        cli->appendInbuf(std::string(buff, bytes));
        std::string line;
        while (ExtractLine(cli->getInbufRef(), line)) {
            std::vector<std::string> split_cmd;
            std::string cmd = line;
            size_t found = cmd.find_first_not_of(" \t\v");
            if (found == std::string::npos)
                continue;
            split_cmd = cmd_split(cmd);
            if (split_cmd.size() && (split_cmd[0] == "PASS" || split_cmd[0] == "pass"))
                this->client_auth(fd, cmd);
            else if (split_cmd.size() && (split_cmd[0] == "NICK" || split_cmd[0] == "nick"))
                this->set_nick(fd, cmd);
            else if (split_cmd.size() && (split_cmd[0] == "USER" || split_cmd[0] == "user"))
                this->set_user(fd, cmd);
            else if (split_cmd.size() && (split_cmd[0] == "QUIT" || split_cmd[0] == "quit")) {
                this->QUIT(fd, cmd);
                return;
            }
            else if (!this->noregistered(fd)) {
                _sendResponse(ERR_NOTREGISTERED(std::string("*")), fd);
            }
            else if (this->noregistered(fd)) {
                if (split_cmd.size() && (split_cmd[0] == "JOIN" || split_cmd[0] == "join"))
                    this->JOIN(fd, cmd);
                else if (split_cmd.size() && (split_cmd[0] == "PRIVMSG" || split_cmd[0] == "privmsg"))
                    this->PRIVMSG(fd, cmd);
                else if (split_cmd.size() && (split_cmd[0] == "INVITE" || split_cmd[0] == "invite"))
                    this->INVITE(fd, cmd);
                else if (split_cmd.size() && (split_cmd[0] == "KICK" || split_cmd[0] == "kick"))
                    this->KICK(fd, cmd);
                else if (split_cmd.size() && (split_cmd[0] == "MODE" || split_cmd[0] == "mode"))
                    this->MODE(fd, cmd);
                else if (split_cmd.size() && (split_cmd[0] == "TOPIC" || split_cmd[0] == "topic"))
                    this->TOPIC(cmd, fd);
            }
        }
    } else if (bytes == 0) {
        quitClient(fd, "Connection closed");
    } else {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return;
        quitClient(fd, "Connection error");
    }
}

void Server::AcceptNewClient(void) {
    Client cli;
    struct sockaddr_in cliadd;
    socklen_t len;
    int incofd;

    len = sizeof(cliadd);
    incofd = accept(this->SerSocketFd, (sockaddr *)&(cliadd), &len);
    if (incofd == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return;
        std::cout << "accept() failed" << std::endl;
        return;
    }
    if (fcntl(incofd, F_SETFL, O_NONBLOCK) == -1) {
        std::cout << "fcntl() failed" << std::endl;
        close(incofd);
        return;
    }
    cli.SetFd(incofd);
    cli.setIpAdd(inet_ntoa(cliadd.sin_addr));
    this->clients.push_back(cli);
    std::cout << "Client <" << incofd << "> Connected" << std::endl;
}

void Server::SerSocket(void) {
    
    struct sockaddr_in add;
    int en;
    
    add.sin_family = AF_INET;
    add.sin_addr.s_addr = INADDR_ANY;
    add.sin_port = htons(this->Port);
    this->SerSocketFd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->SerSocketFd == -1) {
        perror("socket");
        throw std::runtime_error("faild to create socket");
    }
    en = 1;
    if (setsockopt(this->SerSocketFd, SOL_SOCKET, SO_REUSEADDR, &en, sizeof(en)) == -1) {
        perror("setsockopt");
        throw std::runtime_error("faild to set option (SO_REUSEADDR)");
    }
    if (fcntl(this->SerSocketFd, F_SETFL, O_NONBLOCK) == -1) {
        perror("fcntl");
        throw std::runtime_error("faild to set option (O_NONBLOCK)");
    }
    if (bind(this->SerSocketFd, (const struct sockaddr *)&add, sizeof(add)) == -1) {
        perror("bind");
        throw std::runtime_error("faild to bind socket");
    }
    if (listen(this->SerSocketFd, SOMAXCONN) == -1) {
        perror("listen");
        throw std::runtime_error("faild to listen()");
    }
}

void Server::FlushOutbuf(int fd) {
    Client *cli = this->GetClient(fd);
    if (!cli || !cli->hasOutbuf())
        return;
    const std::string &out = cli->getOutbuf();
    ssize_t n = send(fd, out.c_str(), out.size(), MSG_NOSIGNAL);
    if (n > 0) {
        cli->consumeOutbuf(static_cast<size_t>(n));
    } else if (n == 0) {
        quitClient(fd, "Connection closed");
    } else {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return;
        quitClient(fd, "Connection error");
    }
}

bool Server::disconnectClient(int fd) {
    for (size_t i = 0; i < this->channels.size(); ) {
        this->channels[i].remove_client(fd);
        this->channels[i].remove_admin(fd);
        if (this->channels[i].GetClientsNumber() == 0)
            this->channels.erase(this->channels.begin() + i);
        else
            ++i;
    }
    bool removed = false;
    for (size_t i = 0; i < this->clients.size(); i++) {
        if (this->clients[i].GetFd() == fd) {
            this->clients.erase(this->clients.begin() + i);
            removed = true;
            break;
        }
    }
    if (removed)
        close(fd);
    return removed;
}

void Server::ServerInit(int port, std::string pass) {
    this->Port = port;
    this->Password = pass;
    this->SerSocket();
    std::cout << "Server <" << this->SerSocketFd << "> Connected" << std::endl;
    std::cout << "Waiting to accept a connection...\n";
    while (Server::Signal == false) {
        this->buildPollList();
        if (poll(&this->fds[0], this->fds.size(), -1) == -1 && Server::Signal == false)
            throw std::runtime_error("poll failed");
        for (size_t i = 0; i < this->fds.size(); i++) {
            int fd = this->fds[i].fd;
            short re = this->fds[i].revents;
            if (re == 0)
                continue;
            if (fd == this->SerSocketFd) {
                if (re & POLLIN)
                    this->AcceptNewClient();
                continue;
            }
            if (re & (POLLERR | POLLHUP | POLLNVAL)) {
                quitClient(fd, "Connection closed");
                continue;
            }
            if (re & POLLIN) {
                this->ReceiveNewData(fd);
                if (!this->GetClient(fd))
                    continue;
            }
            if (re & POLLOUT)
                this->FlushOutbuf(fd);
        }
    }
    CloseFds();
}

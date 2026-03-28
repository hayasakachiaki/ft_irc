#include "../inc/Server.hpp"

static bool is_effectively_empty_message(const std::string &msg) {
    size_t i = 0;
    while (i < msg.size()) {
        unsigned char c = static_cast<unsigned char>(msg[i]);
        if (c <= 0x20 || c == 0x7f) {
            i++;
            continue;
        }
        if (c == 0xE3 && i + 2 < msg.size()) {
            unsigned char c1 = static_cast<unsigned char>(msg[i + 1]);
            unsigned char c2 = static_cast<unsigned char>(msg[i + 2]);
            if (c1 == 0x80 && c2 == 0x80) {
                i += 3;
                continue;
            }
        }
        return false;
    }
    return true;
}

void Server::PRIVMSG(int fd, std::string cmd) {
    Client *cli = GetClient(fd);
    if (!cli)
        return;
    size_t pos = cmd.find_first_not_of(" \t\v");
    if (pos == std::string::npos)
        return;
    size_t cmd_end = cmd.find_first_of(" \t\v", pos);
    if (cmd_end == std::string::npos) {
        this->senderror(411, cli->GetNick(), cli->GetFd(), " :No recipient given (PRIVMSG)\r\n");
        return;
    }
    size_t target_start = cmd.find_first_not_of(" \t\v", cmd_end);
    if (target_start == std::string::npos) {
        this->senderror(411, cli->GetNick(), cli->GetFd(), " :No recipient given (PRIVMSG)\r\n");
        return;
    }
    size_t target_end = cmd.find_first_of(" \t\v", target_start);
    std::string target = (target_end == std::string::npos) ? cmd.substr(target_start) : cmd.substr(target_start, target_end - target_start);
    size_t text_pos = cmd.find(':', target_end == std::string::npos ? target_start + target.size() : target_end);
    if (text_pos == std::string::npos) {
        this->senderror(412, cli->GetNick(), cli->GetFd(), " :No text to send\r\n");
        return;
    }
    std::string message = cmd.substr(text_pos + 1);
    if (message.empty() || is_effectively_empty_message(message)) {
        this->senderror(412, cli->GetNick(), cli->GetFd(), " :No text to send\r\n");
        return;
    }
    if (target.empty()) {
        this->senderror(411, cli->GetNick(), cli->GetFd(), " :No recipient given (PRIVMSG)\r\n");
        return;
    }
    if (target[0] == '#') {
        std::string chname = target.substr(1);
        Channel *ch = GetChannel(chname);
        if (!ch) {
            senderror(401, target, cli->GetFd(), " :No such nick/channel\r\n");
            return;
        }
        if (!ch->clientInChannel(fd)) {
            senderror(404, cli->GetNick(), target, cli->GetFd(), " :Cannot send to channel\r\n");
            return;
        }
        std::string resp = ":" + makePrefix(*cli) + " PRIVMSG " + target + " :" + message + "\r\n";
        ch->sendTo_all(*this, resp, fd);
    } else {
        Client *dst = GetClientByNick(target);
        if (!dst) {
            senderror(401, target, cli->GetFd(), " :No such nick/channel\r\n");
            return;
        }
        std::string resp = ":" + makePrefix(*cli) + " PRIVMSG " + target + " :" + message + "\r\n";
        _sendResponse(resp, dst->GetFd());
    }
}

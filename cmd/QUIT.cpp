#include "../inc/Server.hpp"

static std::string	parseQuitMessage(const std::string &cmd)
{
	size_t pos = cmd.find_first_not_of(" \t\v");
	if (pos == std::string::npos)
		return "";
	size_t cmd_end = cmd.find_first_of(" \t\v", pos);
	if (cmd_end == std::string::npos)
		return "";
	size_t msg_start = cmd.find_first_not_of(" \t\v", cmd_end);
	if (msg_start == std::string::npos)
		return "";
	if (cmd[msg_start] == ':')
		return cmd.substr(msg_start + 1);
	return cmd.substr(msg_start);
}

void		Server::QUIT(int fd, std::string cmd)
{
	Client *cli = GetClient(fd);
	if (!cli)
	{
		disconnectClient(fd);
		return;
	}
	std::string reason = parseQuitMessage(cmd);
	if (reason.empty())
	{
		std::string nick = cli->GetNick();
		reason = nick.empty() ? "*" : nick;
	}
	quitClient(fd, reason);
}

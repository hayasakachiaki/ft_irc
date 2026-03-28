#include "../inc/Channel.hpp"
#include "../inc/Server.hpp"

Channel::Channel(void)
	: invit_only(0),
	  topic(0),
	  key(0),
	  limit(0),
	  topic_restriction(false),
	  name(""),
	  time_creation(""),
	  password(""),
	  created_at(""),
	  topic_name("")
{
	modes.push_back(std::make_pair('i', false));
	modes.push_back(std::make_pair('t', false));
	modes.push_back(std::make_pair('k', false));
	modes.push_back(std::make_pair('o', false));
	modes.push_back(std::make_pair('l', false));
}

void Channel::SetInvitOnly(int invit_only){this->invit_only = invit_only;}
void Channel::SetTopic(int topic){this->topic = topic;}
void Channel::SetTime(std::string time){this->time_creation = time;}
void Channel::SetKey(int key){this->key = key;}
void Channel::SetLimit(int limit){this->limit = limit;}
void Channel::SetTopicName(std::string topic_name){this->topic_name = topic_name;}
void Channel::SetPassword(std::string password){this->password = password;}
void Channel::SetName(std::string name){this->name = name;}
void Channel::set_topicRestriction(bool value){this->topic_restriction = value;}
void Channel::setModeAtindex(size_t index, bool mode){modes[index].second = mode;}
void Channel::set_createiontime(){
	std::time_t _time = std::time(NULL);
	std::ostringstream oss;
	oss << _time;
	this->created_at = std::string(oss.str());
}

int Channel::GetInviteOnly(){return this->invit_only;}
int Channel::GetTopic(){return this->topic;}
int Channel::GetKey(){return this->key;}
int Channel::GetLimit(){return this->limit;}
int Channel::GetClientsNumber(){return this->clients.size() + this->admins.size();}
int Channel::GetAdminsNumber() const {return this->admins.size();}
int Channel::GetFirstClientFd() const {
	if (this->clients.empty())
		return -1;
	return this->clients[0];
}
bool Channel::Gettopic_restriction() const{return this->topic_restriction;}
bool Channel::getModeAtindex(size_t index){return modes[index].second;}
bool Channel::clientInChannel(int fd) const{
	for(size_t i = 0; i < clients.size(); i++){
		if(clients[i] == fd)
			return true;
	}
	for(size_t i = 0; i < admins.size(); i++){
		if(admins[i] == fd)
			return true;
	}
	return false;
}
std::string Channel::GetTopicName(){return this->topic_name;}
std::string Channel::GetPassword(){return this->password;}
std::string Channel::GetName(){return this->name;}
std::string Channel::GetTime(){return this->time_creation;}
std::string Channel::get_creationtime(){return created_at;}
std::string Channel::getModes(){
	std::string mode;
	for(size_t i = 0; i < modes.size(); i++){
		if(modes[i].first != 'o' && modes[i].second)
			mode.push_back(modes[i].first);
	}
	if(!mode.empty())
		mode.insert(mode.begin(),'+');
	return mode;
}

std::string Channel::clientChannel_list(Server &server) const{
	std::string list;
	for(size_t i = 0; i < admins.size(); i++){
		Client *cli = server.GetClient(admins[i]);
		if (!cli)
			continue;
		list += "@" + cli->GetNick();
		if((i + 1) < admins.size())
			list += " ";
	}
	if(clients.size())
		list += " ";
	for(size_t i = 0; i < clients.size(); i++){
		Client *cli = server.GetClient(clients[i]);
		if (!cli)
			continue;
		list += cli->GetNick();
		if((i + 1) < clients.size())
			list += " ";
	}
	return list;
}
bool Channel::get_client(int fd) const{
	for (std::vector<int>::const_iterator it = clients.begin(); it != clients.end(); ++it){
		if (*it == fd)
			return true;
	}
	return false;
}
bool Channel::get_admin(int fd) const{
	for (std::vector<int>::const_iterator it = admins.begin(); it != admins.end(); ++it){
		if (*it == fd)
			return true;
	}
	return false;
}

void Channel::add_client(int fd){clients.push_back(fd);}
void Channel::add_admin(int fd){admins.push_back(fd);}
void Channel::remove_client(int fd){
	for (std::vector<int>::iterator it = clients.begin(); it != clients.end(); ++it){
		if (*it == fd)
			{clients.erase(it); break;}
	}
}
void Channel::remove_admin(int fd){
	for (std::vector<int>::iterator it = admins.begin(); it != admins.end(); ++it){
		if (*it == fd)
			{admins.erase(it); break;}
	}
}
bool Channel::change_clientToAdmin(int fd){
	size_t i = 0;
	for(; i < clients.size(); i++){
		if(clients[i] == fd)
			break;
	}
	if(i < clients.size()){
		admins.push_back(clients[i]);
		clients.erase(i + clients.begin());
		return true;
	}
	return false;
}

bool Channel::change_adminToClient(int fd){
	size_t i = 0;
	for(; i < admins.size(); i++){
		if(admins[i] == fd)
			break;
	}
	if(i < admins.size()){
		clients.push_back(admins[i]);
		admins.erase(i + admins.begin());
		return true;
	}
	return false;

}

void Channel::sendTo_all(Server &server, const std::string &rpl1)
{
	for(size_t i = 0; i < admins.size(); i++)
		server.queueResponse(admins[i], rpl1);
	for(size_t i = 0; i < clients.size(); i++)
		server.queueResponse(clients[i], rpl1);
}

void Channel::sendTo_all(Server &server, const std::string &rpl1, int fd)
{
	for(size_t i = 0; i < admins.size(); i++){
		if(admins[i] != fd)
			server.queueResponse(admins[i], rpl1);
	}
	for(size_t i = 0; i < clients.size(); i++){
		if(clients[i] != fd)
			server.queueResponse(clients[i], rpl1);
	}
}

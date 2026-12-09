//
// Created by Max Tyson on 09/12/2026.
//

#include <server/resources.h>

using namespace NetServer;
using namespace NetServer::server;
using namespace NetServer::network;
using namespace NetServer::protocol::transport;
using namespace MaxOS;
using namespace MaxOS::KPI;

SocketResourceServer::SocketResourceServer(NetworkManager* network)
: ResourceServer("net", (size_t)ResourceType::NET_SOCKET),
  m_network(network)
{
}

SocketResourceServer::~SocketResourceServer() = default;

Resource* SocketResourceServer::open_as_resource(const string& name, TCPSocket* tcp_socket) {
    NOT_IMPLEMENTED;
}

Resource* SocketResourceServer::open_as_resource(const string& name, UDPSocket* udp_socket) {
    NOT_IMPLEMENTED;
}

Resource* SocketResourceServer::get_resource(const string& name) {
    NOT_IMPLEMENTED;
}

Resource* SocketResourceServer::create_resource(const string& name, size_t flags, uintptr_t data) {
    NOT_IMPLEMENTED;
}

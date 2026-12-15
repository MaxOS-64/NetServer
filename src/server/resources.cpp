//
// Created by Max Tyson on 09/12/2026.
//

#include <server/resources.h>

using namespace NetServer;
using namespace NetServer::server;
using namespace NetServer::network;
using namespace NetServer::protocol::transport;
using namespace LibNet;
using namespace LibNet::address;
using namespace MaxOS;
using namespace MaxOS::KPI;

SocketResource::SocketResource(string const& name, size_t flags, ResourceType type, LibNet::Socket* socket)
: Resource(name, flags, type),
  m_socket(socket)
{
}

SocketResource::~SocketResource() = default;

void SocketResource::open(size_t flags) {
    m_socket->open();
}

void SocketResource::close(size_t flags) {
    m_socket->close();
}

int SocketResource::read(void* buffer, size_t size, size_t flags) {
    return m_socket->recv(buffer, size);
}

int SocketResource::write(const void* buffer, size_t size, size_t flags) {
    return m_socket->send(buffer, size);
}

SocketResourceServer::SocketResourceServer(NetworkManager* network)
: ResourceServer("net", (size_t)ResourceType::NET_SOCKET),
  m_network(network)
{
}

SocketResourceServer::~SocketResourceServer() = default;

Resource* SocketResourceServer::get_resource(const string& name) {

    // Parse address
    auto parts = name.split("://");
    if (parts.size() != 2)
        return nullptr;

    auto type = parts[0];
    auto address = parts[1];

    auto address_parts = address.split(":");
    if (address_parts.size() != 2)
        return nullptr;

    auto ip = ipv4_address_t(address_parts[0]);
    auto port = port_t(address_parts[1].to_int());

    // Get the device that will handle this address
    auto interface = m_network->routing_table().lookup(ip)->interface;
    auto net_stack = m_network->get_network_stack(interface);

    // Start the connection on the socket
    Socket* socket = nullptr;

    if (type == "tcp")
        socket = net_stack->tcp()->connect(ip, port);

    if (type == "udp")
        socket = net_stack->udp()->connect(ip, port);

    // Unknown type
    if (socket == nullptr)
        return nullptr;

    return new SocketResource(name, 0, ResourceType::NET_SOCKET, socket);
}

Resource* SocketResourceServer::create_resource(const string& name, size_t flags, uintptr_t data) {

    // Parse address
    auto parts = name.split("://");
    if (parts.size() != 2)
        return nullptr;

    auto type = parts[0];
    auto address = parts[1];

    auto address_parts = address.split(":");
    if (address_parts.size() != 2)
        return nullptr;

    auto ip = ipv4_address_t(address_parts[0]);
    auto port = port_t(address_parts[1].to_int());

    // Get the device that will handle this address
    auto route = m_network->routing_table().lookup(ip);
    if (route == nullptr)
        return nullptr;
    auto interface = route->interface;
    auto net_stack = m_network->get_network_stack(interface);

    // Start the connection on the socket
    Socket* socket = nullptr;

    if (type == "tcp")
        socket = net_stack->tcp()->listen(port);

    if (type == "udp")
        socket = net_stack->udp()->listen(port);

    // Unknown type
    if (socket == nullptr)
        return nullptr;

    return new SocketResource(name, 0, ResourceType::NET_SOCKET, socket);
}

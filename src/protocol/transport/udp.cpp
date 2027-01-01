/**
 * @file udp.cpp
 * @brief Implementation of the User Datagram Protocol (UDP) handler and socket classes
 *
 * @date 24 November 2022
 * @author Max Tyson
 */

#include <protocol/transport/udp.h>


using namespace MaxOS;
using namespace MaxOS::common;
using namespace MaxOS::KPI;
using namespace LibNet;
using namespace LibNet::protocol;
using namespace LibNet::protocol::transport;
using namespace LibNet::protocol::network;
using namespace LibNet::address;
using namespace NetServer;
using namespace NetServer::interface;
using namespace NetServer::protocol;
using namespace NetServer::protocol::network;
using namespace NetServer::protocol::transport;


UDPPacketHandler::UDPPacketHandler() = default;

UDPPacketHandler::~UDPPacketHandler() = default;

/**
 * @brief Handle the recivement of a UDP message
 *
 * @param socket The socket that received the message
 * @param data The data received
 * @param size The size of the data received
 */
void UDPPacketHandler::handle_packet(UDPSocket* socket, uint8_t* data, uint16_t size) {
}

void UDPPacketHandler::handle_icmp_error(UDPSocket* socket, uint8_t type, uint8_t code, const uint8_t data[4]) {
}


UDPSocket::UDPSocket(UserDatagramProtocol* protocol_provider)
: Socket(SocketType::UDP),
  m_protocol_provider(protocol_provider)
{

}

UDPSocket::~UDPSocket() = default;

void UDPSocket::open() {
    // N/A
}

void UDPSocket::close() {

    // Clear queue
    for (auto& buffer : m_recv_queue)
        delete buffer.data;

    m_recv_queue.clear();
    m_protocol_provider->socket_closed(this);

}


/**
 * @brief send data through the UDP socket
 *
 * @param data The data to send
 * @param size The size of the data
 */
int UDPSocket::send(const void* data, size_t size) {

    return send_to(remote_ip, remote_port, data, size);

}

int UDPSocket::send_to(ipv4_address_t destination, port_t port, const void* data, size_t size) {

    m_protocol_provider->send_udp_packet(this, destination, port, (uint8_t*)data, size);
    return size;

}


int UDPSocket::recv(void* data, size_t size) {

    if (m_recv_queue.empty())
        return 0;

    ByteSpan buffer = m_recv_queue.pop_front();

    // Cap to requested size
    size_t length = buffer.size < size ? buffer.size : size;
    memcpy(data, buffer.data, length);

    delete buffer.data;
    return length;
}


/**
 * @brief Handle the recivement of a UDP payload
 *
 * @param data The data received
 * @param size The size of the data received
 */
void UDPSocket::handle_udp_payload(uint8_t* data, uint16_t size) {

    // Add to the queue
    auto buffer = new uint8_t[size];
    memcpy(buffer, data, size);
    m_recv_queue.push_back({buffer, size});

    for (const auto& handler : m_packet_handlers)
        handler->handle_packet(this, data, size);
}

void UserDatagramProtocol::handle_new_connection(UDPSocket* socket, ipv4_address_t remote_ip, port_t remote_port) {

    socket->listening = false;
    socket->remote_ip = remote_ip;
    socket->remote_port = remote_port;

}

void UserDatagramProtocol::socket_closed(UDPSocket* socket) {
    m_connected_sockets.erase(socket);
    delete socket;
}

/**
 * @brief Construct a new User Datagram Protocol Handler object
 *
 * @param internet_protocol_handler The Internet protocol handler
 * @param error_messages Where to write error messages
 */
UserDatagramProtocol::UserDatagramProtocol(Interface* interface, network::InternetProtocolVersion4* protocol_backend)
: IPV4PacketHandler(protocol_backend, ip_protocol_t::UDP),
  m_interface(interface)
{
}

UserDatagramProtocol::~UserDatagramProtocol() = default;

void UserDatagramProtocol::handle_icmp_error(uint8_t type, uint8_t code, const uint8_t data[4], const uint8_t* original_packet, uint32_t original_size) {

    // Cant contain a IPv4 packet
    if (original_packet == nullptr || original_size < sizeof(ipv4_header_t))
        return;

    auto* ip = (const ipv4_header_t*)original_packet;
    uint32_t header_size = ip->header_length * 4;

    // Wrong protocol
    if (ip->version != 4 || ip->protocol != InternetProtocolType::UDP)
        return;

    // Cant contain a udp packet
    if (header_size < sizeof(ipv4_header_t) || header_size > original_size || original_size - header_size < sizeof(udp_header_t))
        return;

    auto* udp = (const udp_header_t*)(original_packet + header_size);

    // Parse the packet
    auto local_ip = ipv4_address_t(network_to_host(ip->source_ip));
    auto remote_ip = ipv4_address_t(network_to_host(ip->destination_ip));

    uint16_t local_port = network_to_host(udp->source_port);
    uint16_t remote_port = network_to_host(udp->destination_port);

    // Find the socket that originally sent the datagram.
    for (auto& socket : m_connected_sockets) {

        // Not handling connections
        if (socket->listening)
            continue;

        // Not addressed to this packet
        if (socket->local_ip != local_ip || socket->remote_ip != remote_ip || socket->local_port.raw_port() != local_port || socket->remote_port.raw_port() != remote_port)
            continue;

        for (const auto& handler : socket->m_packet_handlers)
            handler->handle_icmp_error(socket, type, code, data);

        return;
    }
}

/**
 * @brief Handle the recivement of an UDP packet
 *
 * @param source_ip The source IP address in big endian
 * @param destination_ip  The destination IP address in big endian
 * @param payload_data The UDP payload
 * @param size The size of the UDP payload
 * @return True if the packet is to be sent back to the sender
 */
bool UserDatagramProtocol::handle_packet(ipv4_packet_t packet) {

    recv_udp_packet(packet);

    // UDP doesnt return packets
    return false;

}


/**
 * @brief Sends a packet to the remote IP and port
 *
 * @param socket The socket to send the packet from
 * @param data The data to send
 * @param size The size of the data
 */
void UserDatagramProtocol::send_udp_packet(UDPSocket* socket, ipv4_address_t destination, port_t port, const uint8_t* data, uint16_t size) {

    // Allocate space for packet
    uint16_t total_size = sizeof(udp_header_t) + size;
    auto* buffer = new uint8_t[total_size];
    auto* header = (udp_header_t*)buffer;

    // Set the header
    header->source_port = host_to_network(socket->local_port.raw_port());
    header->destination_port = host_to_network(port.raw_port());
    header->length = host_to_network(total_size);

    // Fill payload
    if (data != nullptr)
        memcpy(buffer + sizeof(udp_header_t), data, size);

    // Set the checksum (udp doesnt require one)
    header->checksum = 0;

    send(destination, buffer, total_size);
    delete[] buffer;
}


void UserDatagramProtocol::recv_udp_packet(ipv4_packet_t packet) {

    // Cant be a UDP packet
    if (packet.payload_size < sizeof(udp_header_t))
        return;

    auto* header = (udp_header_t*)packet.payload;
    uint16_t local_port = header->destination_port;
    uint16_t remote_port = header->source_port;

    // Find the socket responsible for the connection
    UDPSocket* socket = nullptr;
    for (auto& current_socket : m_connected_sockets) {

        // Not addressed to this socket
        if (current_socket->local_port.raw_port() != network_to_host(local_port))
            continue;

        if (m_protocol_provider->is_broadcast(packet.destination, m_interface)) {

            if (!current_socket->listening)
                continue;

            // Dont fall through and mark as connected to the broadcast address
            socket = current_socket;
            break;
        }

        // Not addressed to this device
        if (current_socket->local_ip != packet.destination)
            continue;

        // Socket waiting for connection
        if (current_socket->listening) {
            socket = current_socket;
            handle_new_connection(socket, packet.source, network_to_host(remote_port));
            break;
        }

        // This socket is connected to a different peer
        if (current_socket->remote_port.raw_port() != network_to_host(remote_port) || current_socket->remote_ip != packet.source)
            continue;

        socket = current_socket;
    }

    // No socket to handle connection
    if (socket == nullptr) {

        // Only send errors to connections
        if (m_protocol_provider->is_broadcast(packet.destination) || packet.destination.is_multicast())
            return;

        m_protocol_provider->icmp()->send_error(packet, ICMPUnreachableCode::PORT_UNREACHABLE);
        return;
    }

    socket->handle_udp_payload(packet.payload + sizeof(udp_header_t), packet.payload_size - sizeof(udp_header_t));
}


/**
 * @brief Connects to a remote host through the UDP protocol
 *
 * @param address The address to connect to in the form "IP:PORT"
 * @return The socket that is connected to the remote host, nullptr if it failed
 */
UDPSocket* UserDatagramProtocol::connect(const string& address) {

    auto parts = address.split(":");
    if (parts.size() != 2)
        return nullptr;

    return connect(parts[0], parts[1].to_uint64());

}

/**
 * Connects the socket to the remote IP and port
 * @param ip The remote IP address in big endian
 * @param port The remote port
 * @return The socket that was connected
 */
UDPSocket* UserDatagramProtocol::connect(ipv4_address_t ip, port_t port) {

    // Create socket to handle this connection
    auto* socket = new UDPSocket(this);
    if (socket == nullptr)
        return nullptr;

    // Configure the socket
    socket->remote_port = port;
    socket->remote_ip = ip;
    socket->local_port = m_free_port++;
    socket->local_ip = m_interface->ipv4_address();

    // Wait for server to push datagrams
    m_connected_sockets.push_back(socket);
    return socket;
}

/**
 * @brief Listens for incoming packets on the port
 *
 * @param port The port to listen on
 * @return The socket that is listening
 */
UDPSocket* UserDatagramProtocol::listen(port_t port) {

    // Create socket to handle the connection when it arrives
    auto* socket = new UDPSocket(this);
    if (socket == nullptr)
        return nullptr;

    // Configure the socket
    socket->listening = true;
    socket->local_port = port;
    socket->local_ip = m_interface->ipv4_address();

    // Wait for client to connect
    m_connected_sockets.push_back(socket);
    return socket;

}
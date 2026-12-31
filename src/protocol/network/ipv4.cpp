/**
 * @file ipv4.cpp
 * @brief Implementation of IPv4 protocol handlers
 *
 * @date 22nd November 2022
 * @author Max Tyson
 */

#include <protocol/network/ipv4.h>

#include "protocol/network/icmp.h"


using namespace MaxOS;
using namespace MaxOS::common;
using namespace MaxOS::KPI;
using namespace LibNet;
using namespace LibNet::protocol;
using namespace LibNet::protocol::link;
using namespace LibNet::protocol::network;
using namespace LibNet::address;
using namespace NetServer;
using namespace NetServer::interface;
using namespace NetServer::network;
using namespace NetServer::protocol;
using namespace NetServer::protocol::network;

/**
 * @brief Construct a new IPV4 Payload Handler object and register it with the Internet Protocol Handler
 *
 * @param protocol_provider The Internet Protocol Handler to register with
 * @param handled_protocol The IP protocol to handle
 */
IPV4PacketHandler::IPV4PacketHandler(InternetProtocolVersion4* protocol_provider, ip_protocol_t handled_protocol) :
    m_protocol_provider(protocol_provider),
    m_handled_protocol(handled_protocol) {
    protocol_provider->add_handler(this);
}

IPV4PacketHandler::~IPV4PacketHandler() = default;

/**
 * @brief Sends an IP packet.
 *
 * @param destination_ip The destination IP address.
 * @param payload_data The payload of the IP packet.
 * @param size The size of the IP packet.
 */
void IPV4PacketHandler::send(ipv4_address_t destination_ip, uint8_t* payload_data, uint32_t size) {

    // Pass to backend
    m_protocol_provider->send_ip_packet(destination_ip, m_handled_protocol, payload_data, size);

}

/**
 * @brief Called when an IP packet is received. (Deafult, does nothing, overide for use)
 *
 * @param source The source IP address.
 * @param destination The destination IP address.
 * @param internetprotocol_payload The payload of the IP packet.
 * @param size The size of the IP packet.
 * @return True if the packet was handled, false otherwise.
 */
bool IPV4PacketHandler::handle_packet(ipv4_packet_t packet) {

    return false;
}

void IPV4PacketHandler::handle_icmp_error(uint8_t type, uint8_t code, const uint8_t data[4], const uint8_t* original_packet, uint32_t original_size) {

}

/**
 * @brief Construct a new Internet Protocol Handler object
 *
 * @param backend The backend Ethernet frame handler.
 * @param own_internet_protocol_address The IP address of this device.
 * @param default_gateway_internet_protocol_address The IP address of the default gateway.
 * @param subnet_mask The subnet mask.
 * @param error_messages Where to write error messages.
 */
InternetProtocolVersion4::InternetProtocolVersion4(Interface* interface, link::EthernetFrameProtocol* protocol_provider, IPV4AddressResolver* resolver, RoutingTable* router) :
    EthernetFramePacketHandler(protocol_provider, EthernetFrameType::IPv4),
    m_interface(interface),
    m_resolver(resolver),
    m_router(router) {
}

InternetProtocolVersion4::~InternetProtocolVersion4() = default;

/**
 * @brief Called when an IP packet is received.
 *
 * @param ethernetframe_payload The payload of the IP packet.
 * @param size The size of the IP packet.
 * @return True if the packet is to be sent back, false otherwise.
 *
 * @todo Set the identifier when sending packets back
 */
bool InternetProtocolVersion4::handle_packet(uint8_t* ethernetframe_payload, uint32_t size) {
    return recv_ip_packet(ethernetframe_payload, size);
}

/**
 * @brief Sends an IP packet.
 *
 * @param destination The destination IP address.
 * @param protocol The protocol of the IP packet.
 * @param data The payload of the IP packet.
 * @param size The size of the IP packet.
 *
 * @todo doesnt work for packets bigger than 1500 bytes as doesnt fragment
 * @todo set identification properly
 */
void InternetProtocolVersion4::send_ip_packet(ipv4_address_t destination, ip_protocol_t protocol, const uint8_t* data, uint32_t size) {

    // Create space for the message
    auto* buffer = new uint8_t[sizeof(ipv4_header_t) + size];
    auto* message = (ipv4_header_t*)buffer;

    // Build the message
    message->version = 4;
    message->header_length = sizeof(ipv4_header_t) / 4;
    message->type_of_service = 0;
    message->total_length = host_to_network((uint16_t)(size + sizeof(ipv4_header_t)));
    message->identifier = 0x100;
    message->flags_and_offset = 0x0040;
    message->time_to_live = 0x40;
    message->protocol = host_to_network((uint8_t)protocol);
    message->destination_ip = host_to_network(destination.raw_address());
    message->source_ip = host_to_network(m_interface->ipv4_address().raw_address());

    // CRC the message
    message->checksum = 0;
    message->checksum = checksum((uint16_t*)message, sizeof(IPV4Header));

    // Fill buffer with payload
    memcpy(buffer + sizeof(ipv4_header_t), data, size);

    // Send message
    mac_t mac = resolve_dest(destination);
    if (mac.raw_address() != 0)
        m_protocol_provider->send_ethernet_frame(mac, m_handled_type, buffer, size + sizeof(ipv4_header_t));

    delete[] buffer;
}

/**
 *
 * @param data
 * @param size
 * @return
 *
 * @todo errors with droppping packets
 */
bool InternetProtocolVersion4::recv_ip_packet(uint8_t* data, uint32_t size) {

    // Cant be a ipv4 packet
    if (size < sizeof(ipv4_header_t))
        return false;

    auto* ip_message = (ipv4_header_t*)data;

    ipv4_address_t source = network_to_host(ip_message->source_ip);
    ipv4_address_t destination = network_to_host(ip_message->destination_ip);
    bool broadcast = is_broadcast(destination);

    // Not for this device
    if (destination != m_interface->ipv4_address() && !broadcast)
        return false;

    // Prevent heart bleed attacks by not reading past the length of the message (ie dont trust user length))
    uint32_t length = network_to_host(ip_message->total_length);
    if (length > size)
        return false;

    uint32_t header_size = ip_message->header_length * 4;
    if (header_size < sizeof(ipv4_header_t) || header_size > length)
        return false;

    if (ip_message->version != 4)
        return false;

    if (ip_message->time_to_live == 0)
        return false;

    // Corrupted
    if (checksum((uint16_t*)data, header_size) != 0)
        return false;


    ipv4_packet_t packet = {
        source,
        destination,

        data,
        length,

        data + header_size,
         length - header_size,

        is_broadcast(destination)

    };

    // Nothing to handle this
    auto handler_iterator = m_packet_handlers.find((ip_protocol_t)network_to_host(ip_message->protocol));
    if (handler_iterator == m_packet_handlers.end() || handler_iterator->second == nullptr) {

        m_icmp->send_error(packet, ICMPUnreachableCode::PROTOCOL_UNREACHABLE);
        return false;

    }

    // Pass packet to upper layer
    bool send_back = handler_iterator->second->handle_packet(packet);
    if (!send_back)
        return false;

    // Reverse addressing to send back to the sender
    ip_message->destination_ip = ip_message->source_ip;
    ip_message->source_ip = host_to_network(destination.raw_address());

    // Reset the message state
    ip_message->time_to_live = IPV4_DEFAULT_TTL;
    ip_message->checksum = 0;
    ip_message->checksum = checksum((uint16_t*)ip_message, 4 * ip_message->header_length);

    return send_back;
}

void InternetProtocolVersion4::add_handler(IPV4PacketHandler* handler) {
    m_packet_handlers.insert(handler->m_handled_protocol, handler);
}

void InternetProtocolVersion4::remove_handler(IPV4PacketHandler* handler) {
    m_packet_handlers.erase(handler->m_handled_protocol);
}

uint16_t InternetProtocolVersion4::checksum(ipv4_packet_t packet) {
    return checksum((uint16_t*)packet.payload, packet.payload_size);
}

/**
 * @brief Creates a checksum for the given data.
 *
 * @param data The data to create a checksum for.
 * @param length_in_bytes The length of the data in bytes.
 * @return The checksum.
 */
uint16_t InternetProtocolVersion4::checksum(const uint16_t* data, uint32_t length_in_bytes) {

    const uint8_t* bytes = (const uint8_t*) data;
    uint32_t sum = 0;

    // Add each 16-bit word in network byte order
    for (uint32_t i = 0; i + 1 < length_in_bytes; i += 2)
        sum += (uint32_t)((bytes[i] << 8) | bytes[i + 1]);

    // Handle an odd trailing byte
    if (length_in_bytes % 2)
        sum += (uint32_t)(bytes[length_in_bytes - 1]) << 8;

    // Fold overflow back into the lower 16 bits
    while (sum >> 16)
        sum = (sum & 0xFFFF) + (sum >> 16);

    // Invert and convert to network byte order
    return host_to_network((uint16_t)~sum);
}

bool InternetProtocolVersion4::is_broadcast(ipv4_address_t address) {

    return is_broadcast(address, m_interface);

}

bool InternetProtocolVersion4::is_broadcast(ipv4_address_t address, Interface* network_interface) {

    // Limited broadcast
    if (address.raw_address() == 0xFFFFFFFF)
        return true;

    auto subnet = network_interface->subnet();
    uint8_t prefix = subnet.prefix_length();

    // No broadcast address on the network
    if (prefix >= 31)
        return false;

    uint32_t mask = prefix == 0 ? 0 : 0xFFFFFFFFu << (32 - prefix);

    uint32_t network = subnet.address().raw_address() & mask;
    uint32_t broadcast = network | ~mask;

    return address.raw_address() == broadcast;
}


mac_t InternetProtocolVersion4::resolve_dest(ipv4_address_t destination){

    if (is_broadcast(destination))
        return BROADCAST_MAC;

    const Route* route = m_router->lookup(destination);
    if (route == nullptr) {
        klog("IP: no route to host\n");
        return 0;
    }

    // Find the address of the next destination for this packet
    ipv4_address_t next_hop = route->gateway.is_unspecified() ? destination : route->gateway;
    mac_t mac = m_resolver->resolve(next_hop);

    if (mac.raw_address() == 0) {
        klog("IP: could not find the MAC of the next hop, dropping\n");
        return 0;
    }

    return mac;
}

InternetControlMessageProtocol* InternetProtocolVersion4::icmp() {
    return m_icmp;
}

void InternetProtocolVersion4::set_icmp(InternetControlMessageProtocol* icmp) {
    m_icmp = icmp;
}

void InternetProtocolVersion4::dispatch_icmp_error(uint8_t type, uint8_t code, const uint8_t data[4], const uint8_t* original_packet, uint32_t original_size) {

    // Cant contain a ICMP error
    if (original_packet == nullptr || original_size < sizeof(ipv4_header_t))
        return;

    auto* ip_message = (const ipv4_header_t*)original_packet;
    uint32_t header_size = ip_message->header_length * 4;

    // Wrong protocol
    if (ip_message->version != 4)
        return;

    // Out of bounds
    if (header_size < sizeof(ipv4_header_t) || header_size > original_size)
        return;

    // Raise to protocol handler
    auto handler_iterator = m_packet_handlers.find((ip_protocol_t)network_to_host(ip_message->protocol));
    if (handler_iterator != m_packet_handlers.end() && handler_iterator->second != nullptr)
        handler_iterator->second->handle_icmp_error(type, code, data, original_packet, original_size);

}

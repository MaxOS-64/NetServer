/**
 * @file icmp.cpp
 * @brief Implementation of the Internet Control Message Protocol (ICMP) handler
 *
 * @date 24th November 2022
 * @author Max Tyson
 */

#include <protocol/network/icmp.h>


using namespace  MaxOS;
using namespace  MaxOS::common;
using namespace  MaxOS::KPI;
using namespace  LibNet;
using namespace  LibNet::protocol;
using namespace  LibNet::protocol::network;
using namespace  LibNet::address;
using namespace  NetServer;
using namespace  NetServer::protocol;
using namespace  NetServer::protocol::network;

/**
 * @brief Constructs an InternetControlMessageProtocol handler.
 *
 * @param internet_protocol_handler The Internet protocol handler to use.
 * @param error_messages The output stream to use for error messages.
 */
InternetControlMessageProtocol::InternetControlMessageProtocol(InternetProtocolVersion4* protocol_provider)
: IPV4PacketHandler(protocol_provider, ICMP)
{
    protocol_provider->set_icmp(this);
}

InternetControlMessageProtocol::~InternetControlMessageProtocol() = default;

void InternetControlMessageProtocol::handle_destination_unreachable(icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size) {

    raise_icmp_error((uint8_t)ICMPType::DESTINATION_UNREACHABLE, icmp->code, icmp->data, original_packet, original_size);

}

void InternetControlMessageProtocol::handle_redirect(icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size) {


    uint32_t gatewate_ip_netorder = 0;
    memcpy(&gatewate_ip_netorder, icmp->data, sizeof(uint32_t));

    auto gateway = ipv4_address_t(network_to_host(gatewate_ip_netorder));
    raise_icmp_error((uint8_t)ICMPType::REDIRECT, icmp->code, nullptr, original_packet, original_size);

}

void InternetControlMessageProtocol::handle_time_exceeded(icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size) {

    raise_icmp_error((uint8_t)ICMPType::TIME_EXCEEDED, icmp->code, icmp->data, original_packet, original_size);

}

void InternetControlMessageProtocol::handle_parameter_problem(icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size) {

    auto pointer = icmp->data[0];
    raise_icmp_error((uint8_t)ICMPType::PARAMETER_PROBLEM, icmp->code, icmp->data, original_packet, original_size);

}

void InternetControlMessageProtocol::raise_icmp_error(uint8_t type, uint8_t code, const uint8_t data[4], const uint8_t* original_packet, uint32_t original_size) {

    m_protocol_provider->dispatch_icmp_error(type, code, data, original_packet, original_size);

}


/**
 * @brief Called by the InternetProtocolProvider when a new packet has arrived
 *
 * @param source  The source IP address of the packet
 * @param destination  The destination IP address of the packet
 * @param payload_data  The payload of the packet
 * @param size The size of the payload

 * @return True if the packet is to be sent back to the sender, false otherwise
 *
 * @todo Reply to ping requests
 * @todo Implement the rest of the ICMP messages
 */
bool InternetControlMessageProtocol::handle_packet(ipv4_packet_t packet)
{

    klog("ICMP received a packet\n");

    // Cannot be a icmp packet
    if(packet.payload_size < sizeof(icmp_header_t))
        return false;

    // Corrupted
    if (InternetProtocolVersion4::checksum(packet) != 0)
        return false;

    auto* icmp = (icmp_header_t*)packet.payload;
    auto* original_packet = (uint8_t*)(packet.payload + sizeof(icmp_header_t));
    size_t original_size = packet.payload_size - sizeof(icmp_header_t);

    switch ((ICMPType)icmp->type) {

        case ICMPType::ECHO_REPLY:
            break;

        case ICMPType::ECHO_REQUEST:

            // Create a response
            icmp -> type = (uint8_t)ICMPType::ECHO_REPLY;
            icmp -> checksum = 0;
            icmp -> checksum = InternetProtocolVersion4::checksum((uint16_t*)icmp, packet.payload_size);

            // Send data back
            return true;

        case ICMPType::DESTINATION_UNREACHABLE:
            handle_destination_unreachable(icmp, original_packet, original_size);
            return false;

        case ICMPType::REDIRECT:
            handle_redirect(icmp, original_packet, original_size);
            return false;

        case ICMPType::TIME_EXCEEDED:
            handle_time_exceeded(icmp, original_packet, original_size);
            return false;

        case ICMPType::PARAMETER_PROBLEM:
            handle_parameter_problem(icmp, original_packet, original_size);
            return false;

        default:
            // Unknown or unsupported ICMP message
            return false;
    }

    return false;
}

/**
 * @brief Sends an ICMP echo request to the specified IP address
 *
 * @param address The IP address to send the request to
 */
void InternetControlMessageProtocol::send_echo_request(ipv4_address_t address) {

    klog("ICMP: Sending echo request\n");

    auto size = sizeof(icmp_header_t) + sizeof(uint32_t);
    auto data = new uint8_t[size];

    auto icmp = (icmp_header_t*)data;
    icmp->type = (uint8_t)ICMPType::ECHO_REQUEST;
    icmp->code = 0;
    icmp->checksum = 0;

    icmp->checksum = InternetProtocolVersion4::checksum((uint16_t*)data, size);
    send(address, data, size);

    delete[] data;
    klog("ICMP: Echo request sent\n");
}

void InternetControlMessageProtocol::send_error(ipv4_packet_t packet, ICMPUnreachableCode code) {

    send_error(packet, ICMPType::DESTINATION_UNREACHABLE, (uint8_t)code, nullptr);
}

void InternetControlMessageProtocol::send_error(ipv4_packet_t packet, ICMPTimeExceededCode code) {

    send_error(packet, ICMPType::TIME_EXCEEDED, (uint8_t)code, nullptr);
}

void InternetControlMessageProtocol::send_error(ipv4_packet_t packet, ICMPRedirectCode code) {

    send_error(packet, ICMPType::REDIRECT, (uint8_t)code, nullptr);
}

void InternetControlMessageProtocol::send_error(ipv4_packet_t packet, ICMPParameterProblemCode code) {

    send_error(packet, ICMPType::PARAMETER_PROBLEM, (uint8_t)code, nullptr);

}

void InternetControlMessageProtocol::send_error(ipv4_packet_t packet, ICMPType type, uint8_t code, const uint8_t header_extra[4]) {

    // Cant be a ICMP error
    if (packet.packet == nullptr || packet.packet_size < sizeof(ipv4_header_t))
        return;

    // Parse header
    auto header = (ipv4_header_t*)packet.packet;

    // Check bounds
    uint32_t header_size = header->header_length * 4;
    if (header_size < sizeof(ipv4_header_t) || header_size > packet.packet_size)
        return;

    // Ensure not copying payload bytes that dont exist
    auto payload_bytes = ERROR_PAYLOAD_INCLUDED_BYTES;
    if (packet.payload_size < payload_bytes)
        payload_bytes = packet.payload_size;

    if (packet.payload_size > packet.packet_size - header_size)
        return;

    // Do not respond to broadcast or multicast packets.
    if (packet.broadcast || m_protocol_provider->is_broadcast(packet.destination))
        return;

    auto size = sizeof(icmp_header_t) + header_size + payload_bytes;
    auto data = new uint8_t[size];

    // Build error
    auto icmp = (icmp_header_t*)data;
    icmp->type = (uint8_t)type;
    icmp->code = code;
    icmp->checksum = 0;

    // Copy per error header data (if it exists)
    memset(icmp->data, 0, sizeof(icmp->data));
    if (header_extra != nullptr)
        memcpy(icmp->data, header_extra, sizeof(icmp->data));

    // Copy offending packet
    memcpy(data + sizeof(icmp_header_t), header, header_size);
    memcpy(data + sizeof(icmp_header_t) + header_size, packet.payload, payload_bytes);

    // Send
    icmp->checksum = InternetProtocolVersion4::checksum((uint16_t*)data, size);
    send(packet.source, data, size);

    delete[] data;
    klog("ICMP: Error sent\n");
    
}

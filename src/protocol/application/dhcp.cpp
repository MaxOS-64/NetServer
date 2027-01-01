//
// Created by Max Tyson on 31/12/2026.
//

#include <protocol/application/dhcp.h>
#include <libnet/protocol/application/dhcp.h>

using namespace NetServer;
using namespace NetServer::protocol;
using namespace NetServer::protocol::application;
using namespace NetServer::protocol::transport;
using namespace NetServer::interface;
using namespace LibNet;
using namespace LibNet::protocol;
using namespace LibNet::protocol::application;
using namespace LibNet::address;
using namespace LibNet::address;
using namespace MaxOS;
using namespace MaxOS::KPI;

DynamicHostConfigurationProtocol::DynamicHostConfigurationProtocol(Interface* interface, UserDatagramProtocol* udp)
: m_interface(interface),
  m_udp(udp)
{

}

DynamicHostConfigurationProtocol::~DynamicHostConfigurationProtocol() = default;

void DynamicHostConfigurationProtocol::send_discover() {

    // Not ready to send yet
    if (m_socket == nullptr)
        return;

    uint8_t packet[DHCP_MAX_PACKET_SIZE] = {};
    size_t offset = 0;

    // Add the header
    bootp_header_t header = build_header(m_transaction_id);
    memcpy(packet + offset, &header, sizeof(bootp_header_t));
    offset += sizeof(bootp_header_t);

    /// Add the magic number
    memcpy(packet + offset, DHCP_MAGIC_COOKIE, sizeof(DHCP_MAGIC_COOKIE));
    offset += sizeof(DHCP_MAGIC_COOKIE);

    // Set the message type
    uint8_t message_type = (uint8_t)DHCPMessageType::DISCOVER;
    append_option(packet, offset, DHCPOption::DHCP_MSG_TYPE, &message_type, 1);
    offset += sizeof(uint8_t);

    // Add requested fields
    const uint8_t requested_options[] = {
        (uint8_t)DHCPOption::SUBNET_MASK,
        (uint8_t)DHCPOption::ROUTER,
        (uint8_t)DHCPOption::DOMAIN_SERVER,
        (uint8_t)DHCPOption::ADDRESS_TIME
    };

    append_option(packet, offset, DHCPOption::PARAMETER_LIST, requested_options, sizeof(requested_options));
    offset += sizeof(requested_options);

    // EOF
    packet[offset++] = (uint8_t)DHCPOption::END;
    while (offset < DHCP_MIN_PACKET_SIZE)
        packet[offset++] = (uint8_t)DHCPOption::PADDING;

    size_t packet_size = offset;
    m_socket->send_to(ipv4_address_t(255, 255, 255, 255), port_t(DHCP_SERVER_PORT), packet, packet_size);
}

bool DynamicHostConfigurationProtocol::send_request() {

      if (m_socket == nullptr)
        return false;

    uint8_t packet[DHCP_MAX_PACKET_SIZE] = {};
    size_t offset = 0;

    // Add the BOOTP header
    bootp_header_t header = build_header(m_transaction_id);
    memcpy(packet + offset, &header, sizeof(bootp_header_t));
    offset += sizeof(bootp_header_t);

    // Add the magic cookie
    memcpy(packet + offset, DHCP_MAGIC_COOKIE, sizeof(DHCP_MAGIC_COOKIE));
    offset += sizeof(DHCP_MAGIC_COOKIE);

    // Set the message type to REQUEST
    uint8_t message_type = (uint8_t)DHCPMessageType::REQUEST;
    append_option(packet, offset, DHCPOption::DHCP_MSG_TYPE, &message_type, 1);
    offset += sizeof(message_type);

    // Claim the offered ip
    uint32_t requested_address = host_to_network(m_assigned_address.raw_address());
    append_option(packet, offset, DHCPOption::ADDRESS_REQUEST, (uint8_t*)&requested_address,sizeof(requested_address));
    offset += sizeof(requested_address);

    // Mark which server the response is for
    uint32_t server_identifier = host_to_network(m_server_address.raw_address());
    append_option(packet, offset, DHCPOption::DHCP_SERVER_ID, (uint8_t*)&server_identifier,sizeof(server_identifier));
    offset += sizeof(server_identifier);

    // Add requested fields
    const uint8_t requested_options[] = {
        (uint8_t)DHCPOption::SUBNET_MASK,
        (uint8_t)DHCPOption::ROUTER,
        (uint8_t)DHCPOption::DOMAIN_SERVER,
        (uint8_t)DHCPOption::ADDRESS_TIME
    };

    append_option(packet, offset,DHCPOption::PARAMETER_LIST, requested_options,sizeof(requested_options));
    offset += sizeof(requested_options);

    // EOF
    packet[offset++] = (uint8_t)DHCPOption::END;
    while (offset < DHCP_MIN_PACKET_SIZE)
        packet[offset++] = (uint8_t)DHCPOption::PADDING;

    // Send the request to the DHCP server
    m_socket->send_to(ipv4_address_t(255, 255, 255, 255), port_t(DHCP_SERVER_PORT), packet, offset);
    return true;
}

bool DynamicHostConfigurationProtocol::parse_options(uint8_t* data, size_t size, DHCPMessageType& message_type, ipv4_address_t& server_identifier, ipv4_address_t& gateway, ipv4_address_t& dns_server, uint32_t& subnet_mask, uint32_t& lease_time)
{
    size_t offset = sizeof(bootp_header_t) + sizeof(DHCP_MAGIC_COOKIE);
    while (offset < size) {

        uint8_t code = data[offset++];

        // Has no length
        if (code == (uint8_t)DHCPOption::PADDING)
            continue;

        // EOF
        if (code == (uint8_t)DHCPOption::END)
            break;

        // Every normal option needs a length byte
        if (offset >= size)
            return false;

        uint8_t length = data[offset++];
        if (length > size - offset)
            return false;

        // Extract options
        const uint8_t* value = data + offset;
        switch ((DHCPOption)code) {

            case DHCPOption::DHCP_MSG_TYPE:

                if (length != 1)
                    return false;

                message_type = (DHCPMessageType)value[0];
                break;

            case DHCPOption::DHCP_SERVER_ID:

                if (length != 4)
                    return false;

                server_identifier = parse_value(value);
                break;

            case DHCPOption::SUBNET_MASK:

                if (length != 4)
                    return false;

                subnet_mask = parse_value(value);
                break;

            case DHCPOption::ROUTER:

                if (length < 4 || length % 4 != 0)
                    return false;

                gateway = parse_value(value);
                break;

            case DHCPOption::DOMAIN_SERVER:

                if (length < 4 || length % 4 != 0)
                    return false;

                dns_server = parse_value(value);
                break;

            case DHCPOption::ADDRESS_TIME:

                if (length != 4)
                    return false;

                lease_time = parse_value(value);
                break;

            default:
                break;
        }

        offset += length;
    }

    return true;
}

bool DynamicHostConfigurationProtocol::handle_message(uint8_t* data, size_t size) {

    // Can't contain a DHCP message
    if (data == nullptr || size < sizeof(bootp_header_t) + sizeof(DHCP_MAGIC_COOKIE))
        return false;

    auto* header = (bootp_header_t*)data;

    if (header->operation != (uint8_t)BOOTPOperation::REPLY)
        return false;

    // Wrong device type
    if (header->hardware_address_type != (uint8_t)DHCPHardwareType::ETHERNET || header->hardware_address_len != DHCP_HARDWARE_ADDRESS_LENGTH)
        return false;

    // Not intended for this machine
    if (header->xid != host_to_network(m_transaction_id))
        return false;

    uint64_t mac = m_interface->mac().raw_address();
    if (memcmp(header->client_mac_address, &mac, DHCP_HARDWARE_ADDRESS_LENGTH) != 0)
        return false;

    // Corrupted packet
    if (memcmp(data + sizeof(bootp_header_t), DHCP_MAGIC_COOKIE, sizeof(DHCP_MAGIC_COOKIE)) != 0)
        return false;

    // Values extracted from DHCP options
    DHCPMessageType message_type = DHCPMessageType::NONE;

    ipv4_address_t server_identifier = 0;
    ipv4_address_t gateway = 0;
    ipv4_address_t dns_server = 0;

    uint32_t subnet_mask = 0;
    uint32_t lease_time = 0;

    if (!parse_options(data, size, message_type, server_identifier, gateway, dns_server, subnet_mask, lease_time))
        return false;


    // Server has offered a address for its network
    if (m_state == DHCPClientState::SELECTING && message_type == DHCPMessageType::OFFER) {

        m_assigned_address = network_to_host(header->assigned_ip_address);
        m_server_address = server_identifier;

        // Claim the offered address
        m_state = DHCPClientState::REQUESTING;
        return send_request();
    }

    // Server has accepted the claim request
    if (m_state == DHCPClientState::REQUESTING && message_type == DHCPMessageType::ACK) {

        uint8_t prefix = Subnet::mask_to_prefix(subnet_mask);

        auto assigned = ipv4_address_t(network_to_host(header->assigned_ip_address));
        auto network_address = ipv4_address_t(assigned.raw_address() & subnet_mask);

        // Apply the confirmed configuration.
        m_subnet_mask = subnet_mask;
        m_gateway_address = gateway;
        m_dns_server = dns_server;
        m_lease_time = lease_time;

        m_interface->configure(assigned, Subnet(network_address, prefix), gateway, dns_server);
        m_state = DHCPClientState::BOUND;

        return true;
    }

    // Error
    if (m_state == DHCPClientState::REQUESTING && message_type == DHCPMessageType::NAK) {
        m_state = DHCPClientState::STOPPED;
        klog("Failed to get DHCP (nak)\n");
        return true;
    }

    return false;

}

uint32_t DynamicHostConfigurationProtocol::parse_value(const uint8_t* data) {

    uint32_t value;
    memcpy(&value, data, sizeof(value));

    return network_to_host(value);
}

void DynamicHostConfigurationProtocol::append_option(uint8_t* buffer, size_t& offset, DHCPOption option, const uint8_t* value, uint8_t length) {

    buffer[offset++] = (uint8_t)option;
    buffer[offset++] = length;

    memcpy(buffer + offset, value, length);
}

bootp_header_t DynamicHostConfigurationProtocol::build_header(uint32_t transaction_id) {

    bootp_header_t out = {};

    out.operation = (uint8_t)BOOTPOperation::REQUEST;
    out.hardware_address_type = (uint8_t)DHCPHardwareType::ETHERNET;
    out.hardware_address_len = DHCP_HARDWARE_ADDRESS_LENGTH;
    out.hops = 0;

    out.xid = host_to_network(transaction_id);

    out.secs = 0;
    out.flags = host_to_network(DHCP_BROADCAST_FLAG);

    out.client_ip_address = 0;
    out.assigned_ip_address = 0;
    out.server_ip_address = 0;
    out.gateway_ip_address = 0;

    uint64_t mac = m_interface->mac().raw_address();
    memcpy(out.client_mac_address, &mac, DHCP_HARDWARE_ADDRESS_LENGTH);

    return out;
}


bool DynamicHostConfigurationProtocol::start() {

    // Already started
    if (m_socket != nullptr)
        return false;

    m_socket = m_udp->listen(DHCP_CLIENT_PORT);
    if (m_socket == nullptr)
        return false;

    // Pseudo random tid
    uint64_t mac = m_interface->mac().raw_address();
    m_transaction_id = (uint32_t)mac * 0x123;

    if (m_transaction_id == 0)
        m_transaction_id = 1;

    // Find the DHCP server
    m_state = DHCPClientState::SELECTING;
    send_discover();

    return true;
}

bool DynamicHostConfigurationProtocol::poll() {

    // Not ready
    if (m_socket == nullptr)
        return false;

    // Not running
    if (m_state == DHCPClientState::STOPPED || m_state == DHCPClientState::BOUND)
        return false;

    uint8_t packet[DHCP_MAX_PACKET_SIZE];
    int received = m_socket->recv(packet, sizeof(packet));

    if (received <= 0)
        return false;

    return handle_message(packet, received);
}
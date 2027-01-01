//
// Created by Max Tyson on 31/12/2026.
//

#ifndef NETSERVER_PROTOCOL_APPLICATION_DHCP_H
#define NETSERVER_PROTOCOL_APPLICATION_DHCP_H

#include <libcommon/mem.h>
#include <libnet/byteorder.h>
#include <libnet/protocol/application/dhcp.h>
#include <protocol/transport/udp.h>
#include <interface/interface.h>

namespace NetServer::protocol::application {

    enum class DHCPClientState {

        STOPPED,
        SELECTING,
        REQUESTING,
        BOUND

    };

    class DynamicHostConfigurationProtocol {

        private:
            interface::Interface* m_interface;
            transport::UserDatagramProtocol* m_udp;
            transport::UDPSocket* m_socket = nullptr;

            DHCPClientState m_state = DHCPClientState::STOPPED;

            uint32_t m_transaction_id = 0;

            LibNet::address::ipv4_address_t m_assigned_address = 0;
            LibNet::address::ipv4_address_t m_server_address = 0;
            LibNet::address::ipv4_address_t m_gateway_address = 0;
            LibNet::address::ipv4_address_t m_dns_server = 0;

            uint32_t m_subnet_mask = 0;
            uint32_t m_lease_time = 0;

            void send_discover();
            bool send_request();

            bool parse_options(uint8_t* data, size_t size, LibNet::protocol::application::DHCPMessageType& message_type, LibNet::address::ipv4_address_t& server_identifier, LibNet::address::ipv4_address_t& gateway, LibNet::address::ipv4_address_t& dns_server, uint32_t& subnet_mask, uint32_t& lease_time);
            bool handle_message(uint8_t* data, size_t size);

            static uint32_t parse_value(const uint8_t* data);
            static void append_option(uint8_t* buffer, size_t& offset, LibNet::protocol::application::DHCPOption option, const uint8_t* value, uint8_t length);

            LibNet::protocol::application::bootp_header_t build_header(uint32_t transaction_id);

        public:
            DynamicHostConfigurationProtocol(interface::Interface* interface, transport::UserDatagramProtocol* udp);
            ~DynamicHostConfigurationProtocol();

            bool start();
            bool poll();
    };


}

#endif //NETSERVER_PROTOCOL_APPLICATION_DHCP_H

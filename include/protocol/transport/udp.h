/**
 * @file udp.h
 * @brief Defines the User Datagram Protocol (UDP) for network communication.
 *
 * @date 24th November 2022
 * @author Max Tyson
 */

#ifndef NETSERVER_PROTOCOL_TRANSPORT_UDP_H
#define NETSERVER_PROTOCOL_TRANSPORT_UDP_H

#include <cstdint>
#include <libcommon/mem.h>
#include <libnet/protocol/transport/udp.h>
#include <libnet/address/port.h>
#include <libnet/socket.h>
#include <protocol/network/icmp.h>
#include <protocol/network/ip.h>

namespace NetServer::protocol::transport {

    // Forward declarations
    class UserDatagramProtocol;
    class UDPSocket;

    /**
     * @class UDPPacketHandler
     * @brief Handles the payload of a UDP packet
     */
    class UDPPacketHandler {
        public:
            UDPPacketHandler();
            ~UDPPacketHandler();

            virtual void handle_packet(UDPSocket* socket, uint8_t* data, uint16_t size);
            virtual void handle_icmp_error(UDPSocket* socket, uint8_t type, uint8_t code, const uint8_t data[4]);
    };

    /**
     * @class UDPSocket
     * @brief A UDP socket
     */
    class UDPSocket : public LibNet::Socket{
        friend class UserDatagramProtocol;

        private:
            UserDatagramProtocol* m_protocol_provider; ///< The UDP handler this socket is connected to
            MaxOS::common::Vector<UDPPacketHandler*> m_packet_handlers;

            MaxOS::common::Vector<MaxOS::common::ByteSpan> m_recv_queue;

        protected:
            bool listening = false; ///< Wether the port is waiting for incoming connections

            LibNet::address::ipv4_address_t local_ip = 0; ///< The IP of this device
            LibNet::address::ipv4_address_t remote_ip = 0; ///< The IP of the remote device
            LibNet::address::port_t local_port = 0; ///< The port on this device
            LibNet::address::port_t remote_port = 0; ///< The port on the remote device

        public:
            UDPSocket(UserDatagramProtocol* protocol_provider);
            ~UDPSocket();

            void open() final;
            void close() final;

            int send(const void* data, size_t size) final;
            int send_to(LibNet::address::ipv4_address_t destination, LibNet::address::port_t port, const void* data, size_t size);
            int recv(void* data, size_t size) final;

            void add_handler(UDPPacketHandler* handler);
            void remove_handler(UDPPacketHandler* handler);

            virtual void handle_udp_payload(uint8_t* data, uint16_t size);
    };

    /**
     * @class UserDatagramProtocol
     * @brief Handles the UDP protocol
     */
    class UserDatagramProtocol : network::IPV4PacketHandler {

        friend class UDPSocket;

        private:
            MaxOS::common::Vector<UDPSocket*> m_connected_sockets;  ///< The list of UDP sockets
            inline static uint16_t m_free_port = 0x8000;            ///< The next free port number
            interface::Interface* m_interface = nullptr;

            void handle_new_connection(UDPSocket* socket, LibNet::address::ipv4_address_t remote_ip, LibNet::address::port_t remote_port);


        protected:
            void socket_closed(UDPSocket* socket);

        public:
            UserDatagramProtocol(interface::Interface* interface, network::InternetProtocolVersion4* protocol_backend);
            ~UserDatagramProtocol();

            void handle_icmp_error(uint8_t type, uint8_t code, const uint8_t data[4], const uint8_t* original_packet, uint32_t original_size) final;
            bool handle_packet(LibNet::protocol::network::ipv4_packet_t packet) final;

            void send_udp_packet(UDPSocket* socket,  LibNet::address::ipv4_address_t destination, LibNet::address::port_t port, const uint8_t* data, uint16_t size);
            void recv_udp_packet(LibNet::protocol::network::ipv4_packet_t packet);

            UDPSocket* connect(const MaxOS::string& address);
            UDPSocket* connect(LibNet::address::ipv4_address_t ip, LibNet::address::port_t port);
            UDPSocket* listen(LibNet::address::port_t port);
    };

}


#endif //NETSERVER_PROTOCOL_TRANSPORT_UDP_H

/**
 * @file icmp.h
 * @brief Defines the Internet Control Message Protocol (ICMP) handler for network communication.
 *
 * @date 24th November 2022
 * @author Max Tyson
 */

#ifndef NETSERVER_PROTOCOL_NETWORK_ICMP_H
#define NETSERVER_PROTOCOL_NETWORK_ICMP_H

#include <cstdint>
#include <libnet/protocol/network/icmp.h>
#include <protocol/network/ipv4.h>

namespace NetServer::protocol::network {

	/**
	 * @class InternetControlMessageProtocol
	 * @brief Handles ICMP packets
	 */
	class InternetControlMessageProtocol : IPV4PacketHandler {

	    private:

	        void handle_destination_unreachable(LibNet::protocol::network::icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size);
	        void handle_redirect(LibNet::protocol::network::icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size);
	        void handle_time_exceeded(LibNet::protocol::network::icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size);
	        void handle_parameter_problem(LibNet::protocol::network::icmp_header_t* icmp, const uint8_t* original_packet, uint32_t original_size);

	        void raise_icmp_error(uint8_t type, uint8_t code, const uint8_t data[4], const uint8_t* original_packet, uint32_t original_size);

	    public:
			InternetControlMessageProtocol(InternetProtocolVersion4* protocol_provider);
			~InternetControlMessageProtocol();

			bool handle_packet(LibNet::protocol::network::ipv4_packet_t packet) final;

	        void send_icmp_packet(uint32_t dst_ip_be, uint8_t protocol, const uint8_t* data, uint32_t size);
	        bool recv_icmp_packet(uint8_t* data, uint32_t size);

			void send_echo_request(LibNet::address::ipv4_address_t address);

	        void send_error(LibNet::protocol::network::ipv4_packet_t packet, LibNet::protocol::network::ICMPUnreachableCode code);
	        void send_error(LibNet::protocol::network::ipv4_packet_t packet, LibNet::protocol::network::ICMPTimeExceededCode code);
	        void send_error(LibNet::protocol::network::ipv4_packet_t packet, LibNet::protocol::network::ICMPRedirectCode code);
	        void send_error(LibNet::protocol::network::ipv4_packet_t packet, LibNet::protocol::network::ICMPParameterProblemCode code);
	        void send_error(LibNet::protocol::network::ipv4_packet_t packet, LibNet::protocol::network::ICMPType type, uint8_t code, const uint8_t header_extra[4]);

	};
}


#endif //NETSERVER_PROTOCOL_NETWORK_ICMP_H

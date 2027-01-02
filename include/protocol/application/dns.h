//
// Created by Max Tyson on 01/01/2027.
//

#ifndef NETSERVER_PROTOCOL_APPLICATION_DNS_H
#define NETSERVER_PROTOCOL_APPLICATION_DNS_H

#include <libnet/protocol/application/dns.h>
#include <libnet/address/ip.h>
#include <interface/interface.h>
#include <protocol/transport/udp.h>

namespace NetServer::protocol::application {

    enum class DNSClientState {

        UNKNOWN,
        STOPPED,
        QUERYING,
        RESOLVED,
        FAILED

    };

    typedef struct DNSCacheEntry {

        LibNet::address::ipv4_address_t address = 0;
        uint64_t expires_at_ms = 0;

    } dns_cache_entry_t;

    typedef struct DNSQuery {

        uint16_t transaction_id = 0;
        DNSClientState state = DNSClientState::QUERYING;

        MaxOS::string domain;
        LibNet::address::ipv4_address_t address = 0;

        uint64_t next_retry_at_ms = 0;
        uint8_t attempts = 0;

    } dns_query_t;

    class DomainNameSystem {

        private:

            interface::Interface* m_interface;
            transport::UserDatagramProtocol* m_udp;

            transport::UDPSocket* m_socket = nullptr;

            MaxOS::common::Vector<dns_query_t> m_pending_queries;
            uint16_t m_next_transaction_id = 1;

            bool try_connect();

            bool encode_domain(dns_query_t* query, uint8_t* packet, size_t& offset);
            void skip_domain(uint8_t* data, size_t size, size_t& offset);

            bool send_query(dns_query_t* query);
            dns_query_t* find_query(uint16_t transaction_id);

            LibNet::address::ipv4_address_t parse_record(uint8_t* data, size_t size, size_t& offset);
            bool handle_response(uint8_t* data, size_t size);

            bool poll_responses();
            bool poll_retries();

        public:

            DomainNameSystem(interface::Interface* interface, transport::UserDatagramProtocol* udp);
            ~DomainNameSystem();

            uint16_t query(MaxOS::string& domain);
            bool poll();

            DNSClientState state(uint16_t transaction_id);
            LibNet::address::ipv4_address_t resolved_address(uint16_t transaction_id);

    };

}

#endif //NETSERVER_PROTOCOL_APPLICATION_DNS_H

//
// Created by Max Tyson on 01/01/2027.
//

#include <protocol/application/dns.h>

using namespace MaxOS;
using namespace MaxOS::common;
using namespace MaxOS::KPI;
using namespace LibNet;
using namespace LibNet::protocol;
using namespace LibNet::protocol::application;
using namespace LibNet::address;
using namespace NetServer;
using namespace NetServer::protocol;
using namespace NetServer::protocol::application;
using namespace NetServer::protocol::transport;
using namespace NetServer::interface;

DomainNameSystem::DomainNameSystem(Interface* interface, UserDatagramProtocol* udp) :
    m_interface(interface),
    m_udp(udp) {
}

DomainNameSystem::~DomainNameSystem() {

    if (m_socket != nullptr)
        m_socket->close();

};

/**
 * @note: Can't connect during the constructor as interface may not be ready yet, so lazy connect on first query. (Safe as the stack that this dns runs on wont be accessible until handed out when ready)
 */
bool DomainNameSystem::try_connect() {

    // Already connected
    if (m_socket != nullptr)
        return true;

    auto dns_server = m_interface->dns();
    if (dns_server.is_unspecified())
        return false;

    m_socket = m_udp->connect(dns_server, port_t(DNS_SERVER_PORT));
    return m_socket != nullptr;

}

bool DomainNameSystem::encode_domain(dns_query_t* query, uint8_t* packet, size_t& offset) {
    auto domain = query->domain.c_str();
    size_t domain_length = query->domain.length();

    // Nothing to query
    if (domain == nullptr || domain_length == 0)
        return false;

    size_t position = 0;
    size_t encoded_name_size = 1;

    while (position < domain_length) {

        size_t label_start = position;

        // Find the end of this label
        while (position < domain_length && domain[position] != '.')
            position++;

        // Cant have no label
        size_t label_length = position - label_start;
        if (label_length == 0)
            return false;

        // Enforce max len
        encoded_name_size += label_length + 1;
        if (encoded_name_size > 255)
            return false;

        // Write label length
        packet[offset++] = (uint8_t)label_length;

        // Write label contents
        memcpy(packet + offset, domain + label_start, label_length);
        offset += label_length;

        // Skip the separator
        if (position < domain_length)
            position++;
    }

    // Terminate the domain name
    packet[offset++] = 0;
    return true;
}

void DomainNameSystem::skip_domain(uint8_t* data, size_t size, size_t& offset) {

    while (offset < size) {

        uint8_t length = data[offset++];

        // Compressed name
        if ((length & 0xC0) == 0xC0) {
            if (offset >= size)
                return;

            offset++;
            return;
        }

        if (length == 0)
            return;

        // Out of bounds
        if (length > size - offset)
            return;

        offset += length;
    }
}

bool DomainNameSystem::send_query(dns_query_t* query) {

    // Invalid query
    if (query == nullptr || m_socket == nullptr)
        return false;

    uint8_t packet[DNS_MAX_PACKET_SIZE] = {};
    size_t offset = 0;

    // Construct the DNS header
    dns_header_t header = {};
    header.transaction_id = host_to_network(query->transaction_id);
    header.flags = host_to_network(DNS_FLAG_RECURSION_DESIRED);
    header.question_count = host_to_network((uint16_t)1);

    // Construct the DNS question
    dns_question_t question = {};
    question.type = host_to_network((uint16_t)DNSRecordType::A);
    question.record_class = host_to_network((uint16_t)DNSRecordClass::INTERNET);

    // Add the header
    memcpy(packet, &header, sizeof(dns_header_t));
    offset = sizeof(dns_header_t);

    // Add the queried domain
    if (!encode_domain(query, packet, offset))
        return false;

    // Add the question
    memcpy(packet + offset, &question, sizeof(dns_question_t));
    offset += sizeof(dns_question_t);

    // DNS it
    int sent = m_socket->send(packet, offset);
    if (sent != (int)offset)
        return false;

    // Schedule the next retransmission
    query->attempts++;
    query->next_retry_at_ms = uptime_ms() + DNS_RETRY_MS;

    return true;

}

dns_query_t* DomainNameSystem::find_query(uint16_t transaction_id) {

    for (auto& query : m_pending_queries)
        if (query.transaction_id == transaction_id)
            return &query;

    return nullptr;
}

ipv4_address_t DomainNameSystem::parse_record(uint8_t* data, size_t size, size_t& offset) {

    // Skip the answer's domain name
    skip_domain(data, size, offset);

    dns_resource_record_t record;
    memcpy(&record, data + offset, sizeof(record));
    offset += sizeof(record);

    uint16_t type = network_to_host(record.type);
    uint16_t record_class = network_to_host(record.record_class);
    uint16_t data_length = network_to_host(record.data_length);

    // Can't fit the data
    if (data_length > size - offset)
        return 0;

    // Only need the IP, gaf about v6
    if (type != (uint16_t)DNSRecordType::A || record_class != (uint16_t)DNSRecordClass::INTERNET) {

        // Move past the record data
        offset += data_length;
        return 0;

    }

    uint32_t raw_address;
    memcpy(&raw_address, data + offset, sizeof(raw_address));

    // Move past the record data
    offset += data_length;
    return {network_to_host(raw_address)};
}

bool DomainNameSystem::handle_response(uint8_t* data, size_t size) {

    // Can't fit a DNS packet
    if (data == nullptr || size < sizeof(dns_header_t))
        return false;

    auto header = (dns_header_t*)data;
    size_t offset = sizeof(dns_header_t);

    // Unknown query
    auto query = find_query(network_to_host(header->transaction_id));
    if (query == nullptr || query->state != DNSClientState::QUERYING)
        return false;

    // Not an answer to a query
    uint16_t flags = network_to_host(header->flags);
    if ((flags & DNS_FLAG_RESPONSE) == 0)
        return false;

    // Wants to manually fetch the rest over tcp (@todo not supported)
    if (flags & DNS_FLAG_TRUNCATED) {
        query->state = DNSClientState::FAILED;
        return false;
    }

    // Error resolving domain
    if ((flags & DNS_RESPONSE_CODE_MASK) != 0) {
        query->state = DNSClientState::FAILED;
        return false;
    }

    // Only one domain was queried
    if (network_to_host(header->question_count) != 1) {
        query->state = DNSClientState::FAILED;
        return false;
    }

    // @todo assuming that its surely its the right name (for now, should decode and check when cbf) ....

    // @todo should prob match
    skip_domain(data, size, offset);

    // Skip the question
    offset += sizeof(dns_question_t);

    // Parse the answer section
    uint16_t answer_count = network_to_host(header->answer_count);
    for (uint16_t i = 0; i < answer_count; ++i) {

        auto ip = parse_record(data, size, offset);
        if (ip.raw_address() == 0)
            continue;

        query->address = ip;
        query->state = DNSClientState::RESOLVED;
        return true;
    }

    // No answer
    query->state = DNSClientState::FAILED;
    return false;
}

bool DomainNameSystem::poll_responses() {

    bool did_work = false;
    uint8_t packet[DNS_MAX_PACKET_SIZE];

    // Process all queued packets
    while (true) {

        int received = m_socket->recv(packet, sizeof(packet));

        // Nothing to process
        if (received == 0)
            break;

        did_work |= handle_response(packet, received);
    }

    return did_work;
}

bool DomainNameSystem::poll_retries() {

    bool did_work = false;
    uint64_t now = uptime_ms();

    for (auto& query : m_pending_queries) {

        // Nothing to retry
        if (query.state != DNSClientState::QUERYING)
            continue;

        // Retry timer hasn't expired
        if (now < query.next_retry_at_ms)
            continue;

        // Give up
        if (query.attempts >= DNS_MAX_ATTEMPTS) {
            query.state = DNSClientState::FAILED;
            did_work = true;
            continue;
        }

        // Resend the query
        if (!send_query(&query))
            query.state = DNSClientState::FAILED;

        did_work = true;
    }


    return did_work;
}

uint16_t DomainNameSystem::query(string& domain) {

    // Nothing to query
    if (domain.empty())
        return 0;

    // Ensure connected
    if (m_socket == nullptr)
        if (!try_connect())
            return 0;

    dns_query_t pending = {};
    pending.domain = domain.to_lower();
    pending.transaction_id = m_next_transaction_id++;

    // 0 is reserved for errors
    if (m_next_transaction_id == 0)
        m_next_transaction_id++;

    // Try send the query
    auto* query = m_pending_queries.push_back(pending);
    if (!send_query(query)) {

        // Failed
        m_pending_queries.erase(query);
        return 0;

    }

    return query->transaction_id;
}

bool DomainNameSystem::poll() {

    // Not connected yet
    if (m_socket == nullptr)
        return false;

    bool did_work = false;

    did_work |= poll_responses();
    did_work |= poll_retries();

    return did_work;
}

DNSClientState DomainNameSystem::state(uint16_t transaction_id) {

    // Unknown query
    auto query = find_query(transaction_id);
    if (query == nullptr)
        return DNSClientState::UNKNOWN;

    return query->state;

}

ipv4_address_t DomainNameSystem::resolved_address(uint16_t transaction_id) {

    // Unknown query
    auto query = find_query(transaction_id);
    if (query == nullptr)
        return 0;

    return query->address;
}


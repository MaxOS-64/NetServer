//
// Created by Max Tyson on 05/11/2026.
//

#include <network/manager.h>

using namespace NetServer;
using namespace NetServer::network;
using namespace LibNet;
using namespace LibNet::address;

NetworkManager::NetworkManager() = default;

NetworkManager::~NetworkManager() = default;

void NetworkManager::add_routes(interface::Interface* interface) {

    // If on same network send straight to the host
    route_t local = { interface->subnet(), ipv4_address_t(), interface };
    m_routing_table.add_route(local);

    // Everything else send via the gateway
    route_t fallback{ Subnet(ipv4_address_t(), 0), interface->gateway(), interface };
    m_routing_table.add_route(fallback);

}

void NetworkManager::add_interface(interface::Interface* interface) {
    m_interfaces.push_back(interface, new NetworkStack(interface, &m_routing_table));
}

void NetworkManager::remove_interface(interface::Interface* interface) {
    m_interfaces.erase(interface);
}

RoutingTable& NetworkManager::routing_table() {
    return m_routing_table;
}

NetworkStack* NetworkManager::get_network_stack(interface::Interface* interface) {

    // Interface doesnt exist
    auto it = m_interfaces.find(interface);
    if (it == m_interfaces.end())
        return nullptr;

    return it->second;
}

bool NetworkManager::poll() {

    // Process all interfaces
    bool did_work = false;
    for (auto& entry : m_interfaces) {

        auto* interface = entry.first;
        auto* net_stack = entry.second;

        bool was_ready = interface->ready();

        did_work |= interface->poll();
        did_work |= net_stack->poll();

        // Device came online this poll so set it up
        if (!was_ready && interface->ready())
            add_routes(interface);
    }
    return did_work;

}

NetworkStack* NetworkManager::default_stack() {

    for (auto& entry : m_interfaces)
        if (entry.first->ready())
            return entry.second;

    return nullptr;
}

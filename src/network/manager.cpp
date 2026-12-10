//
// Created by Max Tyson on 05/11/2026.
//

#include <network/manager.h>

using namespace NetServer;
using namespace NetServer::network;

NetworkManager::NetworkManager() = default;

NetworkManager::~NetworkManager() = default;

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

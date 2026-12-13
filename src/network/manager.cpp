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

void NetworkManager::add_interface(interface::Interface* interface) {
    m_interfaces.push_back(interface, new NetworkStack(interface, &m_routing_table));

    route_t route{
        Subnet(0, 0),
        interface->get_ipv4_address(),
        interface
    };
    m_routing_table.add_route(route);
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

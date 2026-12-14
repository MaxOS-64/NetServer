//
// Created by Max Tyson on 02/11/2026.
//

#ifndef NETSERVER_NETWORK_H
#define NETSERVER_NETWORK_H

#include <network/stack.h>
#include <network/route.h>

namespace NetServer::network {

    class NetworkManager {

        private:
            RoutingTable m_routing_table;

            MaxOS::common::Map<interface::Interface*, NetworkStack*> m_interfaces;

            void add_routes(interface::Interface* interface);

        public:
            NetworkManager();
            ~NetworkManager();

            void add_interface(interface::Interface* interface);
            void remove_interface(interface::Interface* interface);

            RoutingTable& routing_table();
            NetworkStack* get_network_stack(interface::Interface* interface);

            bool poll();
            NetworkStack* default_stack();

    };

}

#endif //NETSERVER_STACK_H

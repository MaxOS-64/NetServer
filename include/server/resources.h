//
// Created by Max Tyson on 09/12/2026.
//

#ifndef NETSERVER_SERVER_RESOURCES_H
#define NETSERVER_SERVER_RESOURCES_H

#include <libkpi/resource.h>
#include <protocol/transport/tcp.h>
#include <protocol/transport/udp.h>
#include <network/manager.h>

namespace NetServer::server {


    /**
     * @class SocketResourceServer
     * @brief A resource server for socket
     */
    class SocketResourceServer : public MaxOS::KPI::ResourceServer{

        private:
            network::NetworkManager* m_network;

            MaxOS::KPI::Resource* open_as_resource(const MaxOS::string& name, protocol::transport::TCPSocket* tcp_socket);
            MaxOS::KPI::Resource* open_as_resource(const MaxOS::string& name, protocol::transport::UDPSocket* udp_socket);

        public:

            explicit SocketResourceServer(network::NetworkManager* network);
            ~SocketResourceServer();

            MaxOS::KPI::Resource* 	get_resource(const MaxOS::string& name) final;
            MaxOS::KPI::Resource* 	create_resource(const MaxOS::string& name, size_t flags, uintptr_t data) final;
    };

}

#endif //NETSERVER_SERVER_RESOURCES_H

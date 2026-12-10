//
// Created by Max Tyson on 09/12/2026.
//

#ifndef NETSERVER_SERVER_RESOURCES_H
#define NETSERVER_SERVER_RESOURCES_H

#include <libkpi/resource.h>
#include <libnet/socket.h>

#include <protocol/transport/tcp.h>
#include <protocol/transport/udp.h>
#include <network/manager.h>


namespace NetServer::server {

    class SocketResource : public MaxOS::KPI::Resource {

        private:
            LibNet::Socket* m_socket;

        public:
            SocketResource(MaxOS::string const& name, size_t flags, MaxOS::KPI::ResourceType type, LibNet::Socket* socket);
            ~SocketResource();

            void open(size_t flags) override;
            void close(size_t flags) override;

            int read(void* buffer, size_t size, size_t flags) override;
            int write(const void* buffer, size_t size, size_t flags) override;

    };


    /**
     * @class SocketResourceServer
     * @brief A resource server for socket
     */
    class SocketResourceServer : public MaxOS::KPI::ResourceServer{

        private:
            network::NetworkManager* m_network;

            MaxOS::KPI::Resource* open_tcp(LibNet::address::ipv4_address_t ip, LibNet::address::port_t port, network::NetworkStack network_stack);
            MaxOS::KPI::Resource* open_udp(LibNet::address::ipv4_address_t ip, LibNet::address::port_t port);

        public:

            explicit SocketResourceServer(network::NetworkManager* network);
            ~SocketResourceServer();

            MaxOS::KPI::Resource* 	get_resource(const MaxOS::string& name) final;
            MaxOS::KPI::Resource* 	create_resource(const MaxOS::string& name, size_t flags, uintptr_t data) final;
    };

}

#endif //NETSERVER_SERVER_RESOURCES_H

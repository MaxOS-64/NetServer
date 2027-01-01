//
// Created by Max Tyson on 01/11/2026.
//

#ifndef LIBNET_INTERFACE_INTERFACE_H
#define LIBNET_INTERFACE_INTERFACE_H

#include <libcommon/vector.h>
#include <libcommon/byte_span.h>
#include <libcommon/macros.h>
#include <libcommon/assert.h>
#include <libnet/address/mac.h>
#include <libnet/address/ip.h>

namespace NetServer::interface {

    class Interface;

    class InterfaceBinding {

        protected:
            Interface* m_interface;

        public:
            InterfaceBinding(Interface* interface);
            ~InterfaceBinding();


            virtual void handle_packet(MaxOS::common::byte_span_t data);
            void send(MaxOS::common::byte_span_t data);
    };

    class Interface {

        private:
            MaxOS::common::Vector<InterfaceBinding*> m_binding;

            LibNet::address::mac_t m_mac_address = 0;
            LibNet::address::ipv4_address_t m_ipv4_address = 0;

            LibNet::address::Subnet m_subnet_mask = {0,0};
            LibNet::address::ipv4_address_t m_gateway = 0;

            LibNet::address::ipv4_address_t m_dns_server = 0;

            bool m_ready = false;

        protected:

            size_t m_mtu_size = 0;

            bool m_driver_ready = false;

            void set_ipv4_address(LibNet::address::ipv4_address_t address);
            void set_mac_address(LibNet::address::mac_t mac);

        public:
            Interface();
            ~Interface();

            void configure(LibNet::address::ipv4_address_t address, LibNet::address::Subnet subnet, LibNet::address::ipv4_address_t gateway, LibNet::address::ipv4_address_t dns_server);

            void bind(InterfaceBinding* binding);
            void unbind(InterfaceBinding* binding);

            void receive(MaxOS::common::byte_span_t data);
            virtual void send(MaxOS::common::byte_span_t data);

            LibNet::address::mac_t mac() const;
            LibNet::address::ipv4_address_t ipv4_address() const;

            LibNet::address::Subnet subnet() const;
            LibNet::address::ipv4_address_t gateway() const;

            LibNet::address::ipv4_address_t dns() const;

            bool ready() const;
            bool driver_ready() const;
            virtual bool poll();

            size_t mtu_size();

    };

};

#endif //LIBNET_INTERFACE_INTERFACE_H

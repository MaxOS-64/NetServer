//
// Created by Max Tyson on 09/12/2026.
//

#ifndef NETSERVER_SERVER_EVENTS_H
#define NETSERVER_SERVER_EVENTS_H

#include <libdriver/server/drivermanager_client.h>
#include <libdriver/generic/ethernet.h>

#include <network/manager.h>
#include <interface/ethernet.h>


namespace NetServer::server {

    class NSDriverManagerEventHanlder : public EventHandler_drivermanager {

        private:
            network::NetworkManager* m_network;

            bool m_initial_scan_done = false;
            MaxOS::common::Vector<MaxOS::string> m_registered_devices;

            void register_device(const MaxOS::string& id);

        public:

            NSDriverManagerEventHanlder(network::NetworkManager* network);
            ~NSDriverManagerEventHanlder();

            void on_driver_ready(mstring id) override;

            bool try_setup();
    };


}

#endif //NETSERVER_SERVER_EVENTS_H

#include "modbusbridge.h"

#ifdef ARDUINO_WT32_ETH01
WiFiServer ModbusTcpListener::server(0);
std::mutex ModbusTcpListener::serverLock;
bool ModbusTcpListener::enabled = false;

ModbusTcpListener::ModbusTcpListener(uint16_t port) : port(port) {}

void ModbusTcpListener::begin() {
    // The bridge task opens the socket on its first accept after networking is ready.
}

void ModbusTcpListener::end() {
    const std::lock_guard<std::mutex> lock(serverLock);
    if (server) {
        server.end();
    }
}

WiFiClient ModbusTcpListener::accept() {
    const std::lock_guard<std::mutex> lock(serverLock);
    if (!enabled) {
        return WiFiClient();
    }
    if (!server) {
        server.begin(port);
        if (!server) {
            server.end();
            return WiFiClient();
        }
    }
    return server.accept();
}

void ModbusTcpListener::setEnabled(bool enable) {
    const std::lock_guard<std::mutex> lock(serverLock);
    enabled = enable;
    if (!enabled && server) {
        server.end();
    }
}
#endif

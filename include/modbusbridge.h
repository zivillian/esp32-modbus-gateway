#ifndef MODBUSBRIDGE_H
#define MODBUSBRIDGE_H

#include <ModbusBridgeWiFi.h>

#ifdef ARDUINO_WT32_ETH01
#include <mutex>

class ModbusTcpListener {
public:
    explicit ModbusTcpListener(uint16_t port);
    void begin();
    void end();
    WiFiClient accept();

    static void setEnabled(bool enabled);

private:
    const uint16_t port;
    static WiFiServer server;
    static std::mutex serverLock;
    static bool enabled;
};

using GatewayModbusBridge = ModbusBridge<ModbusServerTCP<ModbusTcpListener, WiFiClient>>;
#else
using GatewayModbusBridge = ModbusBridgeWiFi;
#endif

#endif

#include <WiFi.h>
#ifdef ARDUINO_WT32_ETH01
#include <ETH.h>
#endif
#include <AsyncTCP.h>
#include <WiFiManager.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <Logging.h>
#include <ModbusClientRTU.h>
#include "config.h"
#include "modbusbridge.h"
#include "pages.h"

#ifdef ARDUINO_WT32_ETH01
#include <lwip/tcp.h>

class GatewayWebServer : public AsyncWebServer {
public:
  using AsyncWebServer::AsyncWebServer;
  bool isListening() const { return _server.status() == LISTEN; }
};

GatewayWebServer webServer(80);
#else
AsyncWebServer webServer(80);
#endif
Config config;
Preferences prefs;
ModbusClientRTU *MBclient;
GatewayModbusBridge MBbridge;
WiFiManager wm;

#ifdef ARDUINO_WT32_ETH01
static constexpr unsigned long ethernetWait = 8000;
static constexpr unsigned long wifiWait = 15000;
static constexpr unsigned long portalRetryInterval = 120000;
static constexpr unsigned long webRetryInterval = 1000;
static unsigned long lastNetworkTime;
static unsigned long portalStartTime;
static unsigned long lastWebAttempt;
static bool wifiFallbackStarted;
static IPAddress activeIp;
static NetworkMode networkMode;

static void updateNetwork() {
  const IPAddress ethernetIp = ETH.localIP();
  const bool ethernetReady = ETH.linkUp() && ethernetIp != IPAddress();
  const bool wifiReady = WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress();
  const bool portalActive = wm.getConfigPortalActive();
  const auto now = millis();

  if (ethernetReady || wifiReady) {
    lastNetworkTime = now;
    if (portalActive) {
      wm.stopConfigPortal();
    }
    if (ethernetReady && WiFi.getMode() != WIFI_OFF) {
      WiFi.mode(WIFI_OFF);
    }
    if (ethernetReady) {
      wifiFallbackStarted = false;
    }
    if (!wm.getConfigPortalActive() && !(WiFi.getMode() & WIFI_AP)) {
      ModbusTcpListener::setEnabled(true);
      if (!webServer.isListening() && now - lastWebAttempt >= webRetryInterval) {
        lastWebAttempt = now;
        webServer.begin();
      }
    }
    const IPAddress ip = ethernetReady ? ethernetIp : WiFi.localIP();
    if (ip != activeIp) {
      debugSerial.printf("[%s] IP %s\n", ethernetReady ? "eth" : "wifi", ip.toString().c_str());
      activeIp = ip;
    }
    return;
  }

  activeIp = IPAddress();
  if (networkMode == NetworkMode::EthernetOnly) {
    return;
  }
  if (portalActive) {
    wm.process();
    if (wm.getConfigPortalActive() && wm.getWiFiIsSaved() &&
        now - portalStartTime >= portalRetryInterval) {
      wm.stopConfigPortal();
    }
    if (!wm.getConfigPortalActive()) {
      lastNetworkTime = millis();
      wifiFallbackStarted = false;
    }
    return;
  }

  const auto offlineTime = now - lastNetworkTime;
  const auto ethernetGrace = networkMode == NetworkMode::WiFiOnly ? 0 : ethernetWait;
  if (!wifiFallbackStarted && offlineTime >= ethernetGrace) {
    dbgln("[wifi] trying saved credentials");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin();
    wifiFallbackStarted = true;
  } else if (wifiFallbackStarted && offlineTime >= ethernetGrace + wifiWait) {
    ModbusTcpListener::setEnabled(false);
    // Both HTTP servers use port 80. Release it while the captive portal runs.
    webServer.end();
    wm.startConfigPortal();
    portalStartTime = millis();
    if (!wm.getConfigPortalActive()) {
      lastNetworkTime = millis();
      wifiFallbackStarted = false;
    }
  }
}
#endif

void setup() {
  debugSerial.begin(115200);
  dbgln();
  dbgln("[config] load")
  prefs.begin("modbusRtuGw");
  config.begin(&prefs);
  debugSerial.end();
  debugSerial.begin(config.getSerialBaudRate(), config.getSerialConfig());
  wm.setClass("invert");
#ifdef ARDUINO_WT32_ETH01
  wm.setConfigPortalBlocking(false);
  wm.setSaveConnectTimeout(10);
  const auto network = config.getNetworkConfig();
  networkMode = network.mode;
  if (networkMode == NetworkMode::WiFiOnly) {
    WiFi.mode(WIFI_STA);
  } else {
    if (!ETH.begin()) {
      dbgln("[eth] initialization failed");
    } else if (network.useStaticIp &&
               !ETH.config(IPAddress(network.address), IPAddress(network.gateway),
                           IPAddress(network.subnet), IPAddress(network.dns))) {
      dbgln("[eth] static IP configuration failed, trying DHCP");
      ETH.config(IPAddress(), IPAddress(), IPAddress());
    }
  }
  lastNetworkTime = millis();
#else
  dbgln("[wifi] start");
  WiFi.mode(WIFI_STA);
  auto reboot = false;
  wm.setAPCallback([&reboot](WiFiManager *wifiManager){reboot = true;});
  wm.autoConnect();
  if (reboot){
    ESP.restart();
  }
  dbgln("[wifi] finished");
#endif
  dbgln("[modbus] start");

  MBUlogLvl = LOG_LEVEL_WARNING;
  RTUutils::prepareHardwareSerial(modbusSerial);
#if defined(RX_PIN) && defined(TX_PIN)
  // use rx and tx-pins if defined in platformio.ini
  modbusSerial.begin(config.getModbusBaudRate(), config.getModbusConfig(), RX_PIN, TX_PIN );
  dbgln("Use user defined RX/TX pins");
#else
  // otherwise use default pins for hardware-serial2
  modbusSerial.begin(config.getModbusBaudRate(), config.getModbusConfig());
#endif

  MBclient = new ModbusClientRTU(config.getModbusRtsPin());
  MBclient->setTimeout(1000);
  MBclient->begin(modbusSerial, 1);
  for (uint8_t i = 1; i < 248; i++)
  {
    MBbridge.attachServer(i, i, ANY_FUNCTION_CODE, MBclient);
  }  
  MBbridge.start(config.getTcpPort(), 10, config.getTcpTimeout());
  dbgln("[modbus] finished");
  setupPages(&webServer, MBclient, &MBbridge, &config, &wm);
#ifndef ARDUINO_WT32_ETH01
  webServer.begin();
#endif
  dbgln("[setup] finished");
}

void loop() {
#ifdef ARDUINO_WT32_ETH01
  updateNetwork();
  delay(25);
#endif
}

#if defined(GADGET_OS_IPV6_DIAGNOSTIC)
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <esp_event.h>
#include <esp_wifi_default.h>
#include <atomic>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <lwip/netdb.h>
#include <lwip/sockets.h>
#include <fcntl.h>
#include <cerrno>

#ifndef GADGET_OS_TEST_NO_IPV4
#define GADGET_OS_TEST_NO_IPV4 0
#endif

namespace {
bool ready = false;
esp_netif_t *station = nullptr;
std::atomic<bool> retry{false};
uint32_t lastRetry = 0;

void wifiEvent(void *, esp_event_base_t, int32_t id, void *data)
{
    if (id == WIFI_EVENT_STA_CONNECTED) {
        Serial.printf("[IPv6 test] link-local initialization: %s\n",
                      esp_err_to_name(esp_netif_create_ip6_linklocal(station)));
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        Serial.printf("[IPv6 test] disconnected reason=%u\n",
                      static_cast<wifi_event_sta_disconnected_t *>(data)->reason);
        retry.store(true);
    }
}
uint32_t lastReport = 0;

void report()
{
    wifi_ap_record_t ap{};
    bool associated = esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
    esp_netif_ip_info_t ipv4{};
    esp_netif_get_ip_info(station, &ipv4);
    char ip[INET_ADDRSTRLEN]{};
    inet_ntop(AF_INET, &ipv4.ip.addr, ip, sizeof(ip));
    Serial.printf("[IPv6 test] no_ipv4=%d associated=%d IPv4=%s SSID=%.32s\n",
                  GADGET_OS_TEST_NO_IPV4, associated, ip, associated ? reinterpret_cast<char *>(ap.ssid) : "");
    esp_ip6_addr_t addresses[CONFIG_LWIP_IPV6_NUM_ADDRESSES]{};
    int count = esp_netif_get_all_ip6(station, addresses);
    for (int i = 0; i < count; ++i) {
        char text[INET6_ADDRSTRLEN]{};
        inet_ntop(AF_INET6, addresses[i].addr, text, sizeof(text));
        Serial.printf("[IPv6 test] address=%s type=%d (global=1, link-local=2, ULA=4)\n",
                      text, esp_netif_ip6_get_addr_type(&addresses[i]));
    }
    for (int i = 0; i < 3; ++i) {
        esp_netif_dns_info_t dns{};
        char address[INET6_ADDRSTRLEN]{};
        if (esp_netif_get_dns_info(station, static_cast<esp_netif_dns_type_t>(i), &dns) == ESP_OK) {
            if (dns.ip.type == ESP_IPADDR_TYPE_V6)
                inet_ntop(AF_INET6, dns.ip.u_addr.ip6.addr, address, sizeof(address));
            else inet_ntop(AF_INET, &dns.ip.u_addr.ip4.addr, address, sizeof(address));
        }
        Serial.printf("[IPv6 test] DNS%d=%s\n", i, address);
    }
    Serial.printf("[IPv6 test] DHCPv4_enabled=%d\n", (esp_netif_get_flags(station) & ESP_NETIF_DHCP_CLIENT) != 0);
    esp_netif_dhcp_status_t status{};
    if (esp_netif_dhcpc_get_status(station, &status) == ESP_OK)
        Serial.printf("[IPv6 test] DHCPv4_status=%d (stopped=%d)\n", status, ESP_NETIF_DHCP_STOPPED);
}

// AF_INET6 only: neither address resolution nor TCP can fall back to IPv4.
void probe(const char *host, bool literal)
{
    addrinfo hints{}, *addresses = nullptr;
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = literal ? AI_NUMERICHOST : 0;
    int error = getaddrinfo(host, "443", &hints, &addresses);
    if (error || !addresses) {
        Serial.printf("[IPv6 test] resolve %s FAILED error=%d\n", host, error);
        return;
    }
    bool success = false;
    for (auto *address = addresses; address && !success; address = address->ai_next) {
        int fd = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
        if (fd < 0) break;
        int flags = fcntl(fd, F_GETFL, 0);
        if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) { close(fd); break; }
        int result = connect(fd, address->ai_addr, address->ai_addrlen);
        if (result == 0) success = true;
        else if (errno == EINPROGRESS) {
            fd_set writable;
            FD_ZERO(&writable); FD_SET(fd, &writable);
            timeval timeout{5, 0};
            if (select(fd + 1, nullptr, &writable, nullptr, &timeout) > 0) {
                int socketError = 0;
                socklen_t length = sizeof(socketError);
                success = getsockopt(fd, SOL_SOCKET, SO_ERROR, &socketError, &length) == 0 && socketError == 0;
            }
        }
        close(fd);
    }
    freeaddrinfo(addresses);
    Serial.printf("[IPv6 test] IPv6 TCP %s:443 %s (TCP only, not TLS/HTTP)\n", host, success ? "PASS" : "FAIL");
}
}

void setup()
{
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0);
    delay(1500);
    Serial.printf("\nIPv6 diagnostic: IPv6=%d SLAAC=%d no_ipv4=%d\n",
                  CONFIG_LWIP_IPV6, CONFIG_LWIP_IPV6_AUTOCONFIG, GADGET_OS_TEST_NO_IPV4);
    // Never format or write settings during a diagnostic.
    if (!LittleFS.begin(false)) { Serial.println("Cannot mount saved settings; stopping."); return; }
    File file = LittleFS.open("/config/wifi.json", "r");
    JsonDocument config;
    if (!file || deserializeJson(config, file)) { Serial.println("Cannot read Wi-Fi settings; stopping."); return; }
    file.close();
    String ssid = config["ssid"] | "";
    String password = config["password"] | "";
    if (ssid.isEmpty()) { Serial.println("No saved SSID; stopping."); return; }
    // Use ESP-IDF directly: Arduino's first-connection retry can restart DHCPv4.
    // Removing the DHCP-client flag before creating the interface prevents this
    // even after authentication failures or reconnects.
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_inherent_config_t base = ESP_NETIF_INHERENT_DEFAULT_WIFI_STA();
#if GADGET_OS_TEST_NO_IPV4
    base.flags = static_cast<esp_netif_flags_t>(base.flags & ~ESP_NETIF_DHCP_CLIENT);
#endif
    esp_netif_config_t netifConfig = ESP_NETIF_DEFAULT_WIFI_STA();
    netifConfig.base = &base;
    station = esp_netif_new(&netifConfig);
    if (!station) { Serial.println("Cannot create station; stopping."); return; }
    ESP_ERROR_CHECK(esp_netif_attach_wifi_station(station));
    ESP_ERROR_CHECK(esp_wifi_set_default_wifi_sta_handlers());
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifiEvent, nullptr));
    wifi_config_t wifi{};
    if (ssid.length() > sizeof(wifi.sta.ssid) || password.length() > sizeof(wifi.sta.password)) {
        Serial.println("Invalid credential lengths; stopping."); return;
    }
    memcpy(wifi.sta.ssid, ssid.c_str(), ssid.length());
    memcpy(wifi.sta.password, password.c_str(), password.length());
    wifi.sta.pmf_cfg.capable = true;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());
    ready = true;
    Serial.println("Waiting for router advertisements. Send p to probe IPv6 routing and DNS; s for status.");
}

void loop()
{
    if (ready && retry.load() && millis() - lastRetry >= 5000) {
        retry.store(false); lastRetry = millis(); esp_wifi_connect();
    }
    if (ready && millis() - lastReport >= 10000) { lastReport = millis(); report(); }
    if (ready && Serial.available()) {
        char command = Serial.read();
        if (command == 's') report();
        if (command == 'p') {
            report();
            probe("2606:4700:4700::1111", true);
            probe("one.one.one.one", false);
        }
    }
    delay(10);
}
#endif

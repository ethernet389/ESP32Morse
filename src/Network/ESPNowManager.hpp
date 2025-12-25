#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>

#include <esp_now.h>
#include <esp_wifi.h>


class ESPNowManager {
 public:
  using MacAddress = std::array<std::uint8_t, 6>;

  using ReceiveCallback = std::function<
    void(const MacAddress& mac_address, const std::uint8_t* data, int size)
  >;

  using SendCallback = std::function<
    void(const MacAddress& mac_address, esp_now_send_status_t status)
  >;

  struct PeerConfig {
    std::uint8_t channel;
    bool encrypt;
    std::array<std::uint8_t, 16> lmk;

    PeerConfig()
      : channel(0)
      , encrypt(false)
    {
      for (auto& e : lmk) e = 0;
    }
  };

 public:
  static ESPNowManager& GetInstance() {
    static ESPNowManager instance;
    return instance;
  }

 public:
  bool Initialize() {
    if (_is_initialized)
      return true;

    if (_instance != nullptr)
      return false;

    _instance = this;

    if (!InitializeWiFi())
      return false;

    esp_err_t init_result = esp_now_init();
    if (init_result != ESP_OK) {
      Cleanup();
      _instance = nullptr;
      return false;
    }

    esp_now_register_recv_cb(OnDataReceived);
    esp_now_register_send_cb(OnDataSent);

    _is_initialized = true;
    return true;
  }

  void Cleanup() {
    _receive_callback = nullptr;
    _send_callback = nullptr;
  }

  bool IsInitialized() const {
    return _is_initialized;
  }

  void Deinitialize() {
    if (!_is_initialized)
      return;

    esp_now_unregister_recv_cb();
    esp_now_unregister_send_cb();

    esp_now_deinit();

    Cleanup();

    _is_initialized = false;
    _instance = nullptr;
  }

 public:
  bool AddPeer(const MacAddress& mac, const PeerConfig& config = {}) {
    if (!_is_initialized)
      return false;

    esp_now_peer_info_t peer_info = {};
    std::memcpy(peer_info.peer_addr, mac.data(), mac.size());
    peer_info.channel = config.channel;
    peer_info.encrypt = config.encrypt;

    if (config.encrypt)
      std::memcpy(peer_info.lmk, config.lmk.data(), config.lmk.size());

    esp_err_t add_result = esp_now_add_peer(&peer_info);
    if (add_result != ESP_OK)
      return false;

    return true;
  }

  bool HasPeer(const MacAddress& mac) const {
    if (!_is_initialized)
      return false;

    esp_now_peer_info_t peer_info;
    return esp_now_get_peer(mac.data(), &peer_info) == ESP_OK;
  }

  bool RemovePeer(const MacAddress& mac) {
    if (!_is_initialized)
      return false;

    esp_err_t remove_result = esp_now_del_peer(mac.data());
    if (remove_result != ESP_OK)
      return false;

    return true;
  }

 public: 
  bool SendData(const MacAddress& mac, const void* data, int size) {
    if (!_is_initialized)
      return false;

    esp_err_t result = esp_now_send(
      mac.data(), 
      reinterpret_cast<const std::uint8_t*>(data),
      size
    );

    if (result != ESP_OK)
      return false;

    return true;
  }

  template <typename T>
  bool SendData(const MacAddress& mac, const T& data) {
    return SendData(mac, reinterpret_cast<const void*>(&data), sizeof(T));
  }

 
 public:
  MacAddress GetSelfMacAddress() const {
    MacAddress mac = {0};

    if (WiFi.getMode() == WIFI_MODE_NULL)
      return mac;

    esp_wifi_get_mac(WIFI_IF_STA, mac.data());
    return mac;
  }

 public:
  void SetReceiveCallback(ReceiveCallback callback) {
    _receive_callback = std::move(callback);
  }
  
  void SetSendCallback(SendCallback callback) {
    _send_callback = std::move(callback);
  }

 private:
  static void OnDataReceived(const uint8_t* mac, const uint8_t* data, int size) {
    if (_instance == nullptr || !_instance->_receive_callback)
      return;

    MacAddress sender_mac;
    std::memcpy(sender_mac.data(), mac, sender_mac.size());

    _instance->_receive_callback(sender_mac, data, size);
  }

  static void OnDataSent(const uint8_t* mac, esp_now_send_status_t status) {
    if (_instance == nullptr || !_instance->_send_callback)
      return;

    MacAddress target_mac;
    std::memcpy(target_mac.data(), mac, target_mac.size());

    _instance->_send_callback(target_mac, status);
  }

 private:
  bool InitializeWiFi() {
    if (!WiFi.mode(WIFI_STA))
      return false;

    esp_wifi_set_ps(WIFI_PS_NONE);
    return true;
  }

 private:
  ESPNowManager() = default;

  ESPNowManager(const ESPNowManager&) = delete;
  ESPNowManager(ESPNowManager&&) = delete;
  ESPNowManager& operator=(const ESPNowManager&) = delete;
  ESPNowManager& operator=(ESPNowManager&&) = delete;

 public:
  ~ESPNowManager() {
    if (_is_initialized)
      Deinitialize();
  }

 private:
  inline static ESPNowManager* _instance = nullptr;

 private: 
  bool _is_initialized = false;
  
  ReceiveCallback _receive_callback;
  SendCallback _send_callback;
};
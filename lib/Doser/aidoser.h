#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>


class AIDoser {
public:
  enum DosingMode : uint8_t {
    MODE_KALK_ONLY = 1,
    MODE_AFR_ONLY = 2,
    MODE_KALK_AFR_MG = 3,
    MODE_2PART_MG = 4,
    MODE_KALK_2PART_MG = 5,
    MODE_KALK_CACL2_NAOH_MG = 6,
  };

  struct ModeCfg {
    const char* keyP1;
    const char* keyP2;
    const char* keyP3;
    const char* keyP4;
  };

  struct DosingConfig {
    float ml_per_day_kalk  = 2000.0f;
    float ml_per_day_afr   = 20.0f;
    float ml_per_day_mg    = 0.0f;
    float ml_per_day_tbd   = 0.0f;
    float ml_per_day_alk   = 0.0f;
    float ml_per_day_ca    = 0.0f;
    float ml_per_day_cacl2 = 0.0f;
    float ml_per_day_naoh  = 0.0f;
  };

  struct DoseScheduleCfg {
    bool enabled = false;
    int startHour = 0;
    int endHour = 0;
    int everyMin = 60;
  };

  struct FlowConfig {
    float kalk = 675.0f;
    float afr  = 645.0f;
    float mg   = 50.0f;
    float tbd  = 50.0f;
  };

  struct PumpPins {
    int kalk = 25;
    int afr  = 26;
    int mg   = 27;
    int tbd  = 22;
  };

  struct BucketState {
    float kalk = 0.0f;
    float afr  = 0.0f;
    float mg   = 0.0f;
    float tbd  = 0.0f;
  };

  struct WifiConfig {
    String ssid;
    String password;
    bool configured = false;
  };

  struct DeviceSettings {
    DosingMode mode = MODE_KALK_ONLY;
    DosingConfig dosing;
    DoseScheduleCfg schedule;
    FlowConfig flow;
    PumpPins pins;
    BucketState buckets;
    float tankVolumeL = 1135.6f;
    bool emergencyStop = false;
    float minDoseSec = 1.0f;
  };

  explicit AIDoser(const String& deviceName = "AIDoser");

  void begin();
  void tick();

  void startNetwork();
  void startConfigPortal();
  void stopConfigPortal();
  bool configPortalActive() const;
  bool connectToSavedWifi(uint32_t timeoutMs = 20000);
  bool connectToWifi(const String& ssid, const String& password, uint32_t timeoutMs = 20000);
  bool wifiConfigured() const;
  void saveWifiCredentials(const String& ssid, const String& password);

  void setEmergencyStop(bool enabled);
  bool emergencyStop() const;

  void setDosingMode(DosingMode mode, const char* why = nullptr);
  DosingMode dosingMode() const;
  const char* dosingModeLabel() const;
  ModeCfg modeCfg() const;
  bool modeHasPump(int pumpIndex) const;

  DeviceSettings& settings();
  const DeviceSettings& settings() const;

  void saveAllToPrefs();
  void loadAllFromPrefs();
  void clearPendingBuckets(const char* why = nullptr);

  void setDoseSchedule(bool enabled, int startHour, int endHour, int everyMin);
  void setTankVolumeL(float liters);
  void setMinDoseSec(float sec);
  void setFlowMlPerMin(float kalk, float afr, float mg, float tbd);
  void setDosingMlPerDay(const DosingConfig& dosing);

  void rebuildScheduleSlots();
  void primeDoseSlotsForToday();
  void updatePumpSchedules();

  void addCurrentSlotToBuckets();
  void processBucketDosing();
  bool liveDoseMl(int pumpIndex, float ml, const char* source = "live");
  bool calibratePumpSeconds(int pumpIndex, float sec, const char* source = "calibration");

private:
  static constexpr int MAX_DOSE_SLOTS = 96;

  String _deviceName;
  DeviceSettings _settings;
  WifiConfig _wifi;
  WebServer _server;
  bool _configPortalActive = false;
  bool _routesRegistered = false;
  bool _rebootPending = false;
  uint32_t _rebootAtMs = 0;
  String _mdnsHost = "aidoser";

  int _doseSlotsPerDay = 3;
  int _doseHours[MAX_DOSE_SLOTS] = {9, 12, 15};
  int _doseMinutes[MAX_DOSE_SLOTS] = {30, 30, 30};
  bool _slotDone[MAX_DOSE_SLOTS] = {false};
  bool _doseSlotsPrimed = false;
  int _lastDoseWindowDay = -1;

  float _secPerDoseP1 = 0.0f;
  float _secPerDoseP2 = 0.0f;
  float _secPerDoseP3 = 0.0f;
  float _secPerDoseP4 = 0.0f;

  uint32_t _lastScheduleTickMs = 0;
  uint32_t _lastBucketProcessMs = 0;

  void configurePins();
  void handleConfigPortal();
  void registerRoutes();
  void ensureServerStarted();

  String buildStatusJson() const;
  String buildSettingsJson() const;
  String buildApiResponse(bool ok, const String& message) const;
  String modeKeyForPump(int pumpIndex) const;
  String modeSummaryText() const;
  String localIpString() const;
  String activeSsidString() const;

  bool beginMdns();
  String mdnsUrl() const;
  String lanUrl() const;

  bool parseJsonBody(JsonDocument& doc);
  void sendJson(int code, const String& body);

  static float clampf(float v, float lo, float hi);
  static int clampInt(int v, int lo, int hi);
  static bool isTimeValid(const tm& t);

  int nowSeconds() const;
  int pumpToPin(int pumpIndex) const;
  float getPumpFlowByIndex(int pumpIndex) const;
  float* bucketPtrForPump(int pumpIndex);
  float mlPerDayForKey(const char* key) const;
  float planMlPerDayForPump(int pumpIndex) const;
  float secPerDoseForPump(int pumpIndex) const;
  bool runPumpSeconds(int pin, float durationSec);
  bool doseAndLog(int pumpIndex, const char* pumpName, float ml, float flowMlPerMin, const char* source);
  bool scheduleWraps() const;
  int scheduleSlotIndex(const tm& t) const;
  int windowStartYday(const tm& t) const;

  void saveModeToPrefs();
  void loadModeFromPrefs();
  void saveDosingToPrefs();
  void loadDosingFromPrefs();
  void saveFlowToPrefs();
  void loadFlowFromPrefs();
  void saveBucketsToPrefs();
  void loadBucketsFromPrefs();
  void initBucketPrefs();
  void saveScheduleToPrefs();
  void loadScheduleFromPrefs();
  void saveTankToPrefs();
  void loadTankFromPrefs();
  void saveRuntimeToPrefs();
  void loadRuntimeFromPrefs();
  void saveWifiToPrefs();
  void loadWifiFromPrefs();
};

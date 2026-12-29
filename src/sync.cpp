
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <subsonic.h>
#include <time.h>

int status = WL_IDLE_STATUS;
void _printWiFiStatus();
bool _full_sync(HTTPClient& client);
bool _incremental_sync(HTTPClient& client, uint64_t lastSync);
bool _reconciliation_sync(HTTPClient& client);
Preferences prefs;

bool run_sync(HTTPClient& client) {
    prefs.begin("earworm", true);
    uint64_t lastIncremental = prefs.getULong64("lastSync");
    uint64_t lastFull = prefs.getULong64("lastFull");
    prefs.end();
    if (lastFull == 0) {
        return _full_sync(client);
    }
    if (!_incremental_sync(client, -1)) {
        Serial.println("Incremental Sync failed");
        return false;
    }
    // if ((millis() - lastFull) > (30 * 24 * 60 * 60 * 1000) && !_reconciliation_sync(client)) {
    //     Serial.println("Reconciliation Sync failed");
    //     return false;
    // }
    return true;
}

bool _full_sync(HTTPClient& client) {
    //TODO: Handle download list
    if (!get_indexes(client, 0)) {
        Serial.println("Full Sync failed");
        return false;
    }
    uint32_t now = millis();

    //TODO: get_albums for each artist
    //TODO: Update library.json
    prefs.begin("earworm", false);
    prefs.putULong64("lastSync", now);
    prefs.putULong64("lastFull", now);
    prefs.end();
    return true;
}
/**
 * 
 */
bool _incremental_sync(HTTPClient& client, uint64_t lastSync) {
    //TODO: Handle download list
    if (!get_indexes(client, lastSync)) {
        Serial.println("incremental sync failed");
        return false;
    }
    //TODO: Update library.json
    uint32_t now = millis();
    prefs.begin("earworm", false);
    prefs.putULong64("lastSync", now);
    prefs.end();
    return true;
}

bool _reconciliation_sync(HTTPClient& client) {
    /*
    Fetch the full artist index via get_indexes(0) and diff against library.json.
    Removes any local tracks, albums, or artists no longer present on the server.
    Updates last_full_sync timestamp on completion.
    Returns true if completed without errors.
    */
   return true;
}

int _process_download_queue(HTTPClient& client) {
    //TODO: Download new content
    return 0;
}

bool handle_wifi_connection(String SSID, String Password, uint32_t timeout) {
    uint32_t start = millis();
    Serial.print("Attempting to connect to SSID: ");
    Serial.print(SSID);
    WiFi.begin(SSID, Password);
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start >= timeout) {
            WiFi.disconnect(true);
            return false;
        }
        delay(500);
        Serial.print(".");
    }

    Serial.println("");
    Serial.println("Connected to WiFi");
    configTime(0,0,"pool.ntp.org", "time.nist.gov");
    start = millis();
    while (time(nullptr) < 1700000000 && (millis() - start) < 5000) {
        delay(500);
    }
    _printWiFiStatus();
    return true;
}
// put function definitions here:
void _printWiFiStatus() {
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  long rssi = WiFi.RSSI();
  Serial.print("signal strength (RSSI): ");
  Serial.print(rssi);
  Serial.println(" dBm");
}


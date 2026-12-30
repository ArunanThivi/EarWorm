
#include <Arduino.h>
#include <WiFi.h>
#include <MD5Builder.h>
#include <ArduinoJson.h>
#include <SdFat.h>
#include <HTTPClient.h>
#include <subsonic.h>
#include <playlist_manager.h>


// //Define IP of navidrome server 
const String APIVersion = "1.16.1";
const String appName = "EarWorm";
const int PORT = 4533;

String serverURL;
String username;
String password;

String _generateSalt(int length);
Auth _generateAuth(String password);

SdFat sd;

bool authenticate(HTTPClient& client, String _serverURL, String _username, String _password) {
    Auth auth = _generateAuth(_password); 
    String url = "http://"+_serverURL+":"+String(PORT)
    + "/rest/ping?u="+ _username
    + "&t=" + auth.token
    + "&s=" + auth.salt
    + "&v=" + APIVersion
    + "&c=" + appName
    + "&f=json";
    //Debug for printing the request
    Serial.println(url.c_str());
    client.begin(url);
    client.setTimeout(5000);
    int statusCode = client.GET();
    String response = client.getString();
    client.end();
    if (statusCode == 200 && response.indexOf("\"status\":\"ok\"") != -1) {
        Serial.println("Successfully authenticated");
        username = _username;
        password = _password;
        serverURL = _serverURL;
        return true;
    } else {
        Serial.println("Subsonic auth FAILED");
        return false;
    }   
}

int get_albums(HTTPClient& client, String type, int size, int offset, Album* album_array, int max_count) {
    Auth auth = _generateAuth(password);
    String url = "http://"+serverURL+":"+String(PORT)
        + "/rest/getAlbumList2?"
        + "type=" + type
        + "&size=" + size
        + "&offset=" + offset
        + "&u="+ username
        + "&t=" + auth.token
        + "&s=" + auth.salt
        + "&v=" + APIVersion
        + "&c=" + appName
        + "&f=json";
    //Debug for printing the request
    Serial.println(url.c_str());
    client.begin(url);
    client.setTimeout(5000);
    int statusCode = client.GET();
    String response = client.getString();
    client.end();
    if (statusCode != 200) {
        Serial.print("HTTP Response not ok :'( Status Code: ");
        Serial.println(statusCode);
        return -1;
    }
    if (response.indexOf("\"status\":\"ok\"") == -1) {
        Serial.print("Response not ok");
        Serial.println(response.indexOf("\"status\":"));
        return -1;
    }

    int count = 0;
    JsonDocument filter;
    JsonObject filter_album = filter["subsonic-response"]["albumList2"]["album"][0].to<JsonObject>();
    filter_album["id"] = true;
    filter_album["name"] = true;
    filter_album["displayArtist"] = true;
    filter_album["genre"] = true;
    filter_album["songCount"] = true;
    filter_album["coverArt"] = true;
    
    JsonDocument albums;
    DeserializationError error = deserializeJson(albums, response, DeserializationOption::Filter(filter));
    if (error) {
        Serial.print("deserializeJson() failed: ");
        Serial.println(error.c_str());
        return -1;
    }
    for (JsonObject album : albums["subsonic-response"]["albumList2"]["album"].as<JsonArray>()) {
        if (count >= max_count) break;
        album_array[count].id = album["id"] | "";
        album_array[count].name = album["name"] | "";
        album_array[count].artist = album["displayArtist"] | "";
        album_array[count].genre = album["genre"] | "";
        album_array[count].coverArt = album["coverArt"] | "";
        album_array[count].songCount = (album["songCount"] | 0);
        count++;
    }

    return count;
}

int get_songs(HTTPClient& client, String album_id, Song* song_array, int max_count) {
    Auth auth = _generateAuth(password);
    String url = "http://"+serverURL+":"+String(PORT)
        + "/rest/getAlbum?"
        + "id=" + album_id
        + "&u="+ username
        + "&t=" + auth.token
        + "&s=" + auth.salt
        + "&v=" + APIVersion
        + "&c=" + appName
        + "&f=json";
    //Debug for printing the request
    Serial.println(url.c_str());
    client.begin(url);
    client.setTimeout(5000);
    int statusCode = client.GET();
    String response = client.getString();
    client.end();
    if (statusCode != 200) {
        Serial.print("HTTP Response not ok :'( Status Code: ");
        Serial.println(statusCode);
        return -1;
    }
        if (response.indexOf("\"status\":\"ok\"") == -1) {
        Serial.print("Response not ok");
        Serial.println(response.indexOf("\"status\":"));
        return -1;
    }

    int count = 0;
    JsonDocument filter;
    JsonObject filter_song = filter["subsonic-response"]["album"]["song"][0].to<JsonObject>();
    filter_song["id"] = true;
    filter_song["title"] = true;
    filter_song["album"] = true;
    filter_song["displayArtist"] = true;
    filter_song["displayAlbumArtist"] = true;
    filter_song["genre"] = true;
    filter_song["duration"] = true;
    
    JsonDocument songs;
    DeserializationError error = deserializeJson(songs, response, DeserializationOption::Filter(filter));
    if (error) {
        Serial.print("deserializeJson() failed: ");
        Serial.println(error.c_str());
        return -1;
    }
    for (JsonObject song : songs["subsonic-response"]["album"]["song"].as<JsonArray>()) {
        if (count >= max_count) break;
        song_array[count].id = song["id"] | "";
        song_array[count].title = song["title"] | "";
        song_array[count].album = song["album"] | "";
        song_array[count].artist = song["displayArtist"] | "";
        song_array[count].albumartist = song["displayAlbumArtist"] | "";
        song_array[count].genre = song["genre"] | "";
        song_array[count].duration = (song["duration"] | 0) * 1000UL;
        count++;
    }

    return count;
}

bool download_track(HTTPClient& client, String song_id, String filepath) {
    Auth auth = _generateAuth(password);
    String url = "http://"+serverURL+":"+String(PORT)
        + "/rest/stream?"
        + "id=" + song_id //Change argument to Song*
        + "&maxBitRate=192"
        + "&format=mp3"
        + "&estimateContentLength=true"
        + "&u="+ username
        + "&t=" + auth.token
        + "&s=" + auth.salt
        + "&v=" + APIVersion
        + "&c=" + appName
        + "&f=json";
    //Debug for printing the request
    Serial.println(url.c_str());
    client.begin(url);
    client.setTimeout(5000);
    int statusCode = client.GET();
    String response = client.getString();
    client.end();
    if (statusCode != 200) {
        Serial.print("HTTP Response not ok :'( Status Code: ");
        Serial.println(statusCode);
        return false;
    }
    // Serial.println(response); 4MB file too big to print, assume it works.
    //TODO: write response to file.
    return true;
}

bool download_cover_art(HTTPClient& client, String cover_id, String filepath) {
    if (sd.exists(filepath+"/cover.jpg")) return true;
    if (!sd.exists(filepath)) {
        if (!sd.mkdir(filepath, true)) {
            Serial.printf("Error creating path %s\n", filepath.c_str());
            return false;
        }
    }
    Auth auth = _generateAuth(password);
    String url = "http://"+serverURL+":"+String(PORT)
        + "/rest/getCoverArt?"
        + "id=" + cover_id
        + "&size=200"
        + "&u="+ username
        + "&t=" + auth.token
        + "&s=" + auth.salt
        + "&v=" + APIVersion
        + "&c=" + appName
        + "&f=json";
    //Debug for printing the request
    Serial.println(url.c_str());
    client.useHTTP10(true);
    client.begin(url);
    client.setTimeout(5000);
    int statusCode = client.GET();
    int payloadSize = client.getSize();
    NetworkClient* stream = client.getStreamPtr();
    uint8_t buf[512];
    if (statusCode != 200) {
        Serial.print("HTTP Response not ok :'( Status Code: ");
        Serial.println(statusCode);
        client.end();
        return false;
    }
    File32 file = sd.open(filepath + "/cover.jpg", O_CREAT | O_WRONLY);
    if (!file) {
        Serial.println("Failed to create cover.jpg");
        client.end();
        return false;
    }
    uint bytes_written = 0;
    uint32_t start = millis();
    do
    {
        while (!stream->available() && (millis() - start) < 10000) delay(1);
        size_t bytesRead = stream->read(buf, 512);
        bytes_written += file.write(buf, bytesRead);

    } while (client.connected() && (millis() - start) < 10000);
    if (bytes_written < payloadSize) {
        Serial.println("Failed to write data to cover.jpg");
        file.close();
        client.end();
        if (!sd.remove(filepath+"/cover.jpg")) {
            Serial.println("Could not delete partial file");
        }
        return false;
    }
    client.end();
    file.close();
    return true;

}

bool library_changed(HTTPClient& client, uint64_t modifiedSince) {
    Auth auth = _generateAuth(password);
    String url = "http://"+serverURL+":"+String(PORT)
        + "/rest/getIndexes?"
        + "ifModifiedSince=" + modifiedSince
        + "&u="+ username
        + "&t=" + auth.token
        + "&s=" + auth.salt
        + "&v=" + APIVersion
        + "&c=" + appName
        + "&f=json";
    Serial.println(url.c_str());
    client.begin(url);
    client.setTimeout(5000);
    int statusCode = client.GET();
    String response = client.getString();
    client.end();
        if (statusCode != 200) {
        Serial.print("HTTP Response not ok :'( Status Code: ");
        Serial.println(statusCode);
        return -1;
    }
    if (response.indexOf("\"status\":\"ok\"") == -1) {
        Serial.print("Response not ok");
        Serial.println(response.indexOf("\"status\":"));
        return -1;
    }
    //TODO: Check if response is empty (true if so)
    return true;

}

void scrobble() {
    //TODO
    return;
}

//Private functions
String _generateSalt(int length) {
  const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
  String res = "";
  for (int i = 0; i < length; i++) {
    res +=  charset[esp_random() % (sizeof(charset) - 1)];
  }
  return res;
}

Auth _generateAuth(String password) {
  MD5Builder md5;
  Auth res;
  String salt = _generateSalt(16);
  char saltedPass[128];
  snprintf(saltedPass, 128, "%s%s", password.c_str(), salt.c_str());
  md5.begin();
  md5.add(saltedPass);
  md5.calculate();
  res.salt = salt;
  res.token = md5.toString();
  return res;
}
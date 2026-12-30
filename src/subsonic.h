
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>

struct Auth {
  String salt;
  String token;
};

struct Album {
  String id;
  String name;
  String artist;
  String coverArt;
  String genre;
  int songCount;
};

struct Song {
    String id;
    String title;
    String album;
    String artist;
    String albumartist;
    String genre;
    uint32_t duration; //ms
};


bool authenticate(HTTPClient& client, String serverURL, String username, String password);

int get_albums(HTTPClient& client, String type, int size = 50, int offset, Album* album_array, int max_count);

int get_songs(HTTPClient& client, String album_id, Song* song_array, int max_count);

bool download_track(HTTPClient& client, String song_id, String filepath);

bool download_cover_art(HTTPClient& client, String album_id, String filepath);

bool library_changed(HTTPClient& client, uint64_t modifiedSince);

void scrobble();
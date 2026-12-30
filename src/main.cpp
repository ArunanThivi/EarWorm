
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <credentials.h>
#include <MD5Builder.h>
#include <SdFat.h>
#include <sync.h>
#include <subsonic.h>
#include <audio_player.h>
#include <playlist_manager.h>




TFT_eSPI tft = TFT_eSPI(TFT_CS, TFT_DC);

//Define IP of navidrome server 

WiFiClient wifi;
HTTPClient client;

void setup() {
  Serial.begin(115200);
  while (!Serial) {;}

  // pinMode(SD_CS_PIN, OUTPUT);
  // digitalWrite(SD_CS_PIN, HIGH);

  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, LOW);

  delay(50);

  SPI.begin();



  // tft.init();
  // tft.fillScreen(TFT_BLACK);
  // tft.drawRect(0, 0, tft.width(), tft.height(), TFT_GREEN);

  // // Set "cursor" at top left corner of display (0,0) and select font 4
  // tft.setCursor(0, 4, 4);

  // // Set the font colour to be white with a black background
  // tft.setTextColor(TFT_WHITE);

  // // We can now plot text on screen using the "print" class
  // tft.println(" Initialised default\n");
  // tft.println(" White text");
  
  // tft.setTextColor(TFT_RED);
  // tft.println(" Red text");
  
  // tft.setTextColor(TFT_GREEN);
  // tft.println(" Green text");
  
  // tft.setTextColor(TFT_BLUE);
  // tft.println(" Blue text");
  if (!init_playlist_manager()) {
    Serial.println("Error initializing Playlist Manager");
    while (true) { delay(1000); }
  }
  Serial.println("Playlist Manager initialized");

  if (!init_player()) {
    Serial.println("Error initializing Audio Player");
    while (true) { delay(1000); }
  }
  Serial.println("Audio Player initialized");

  Credentials creds = loadCredentials();
  
  if (!creds.valid) {
    Serial.println("Error retrieving credentials");
  }

  if (!handle_wifi_connection(creds.SSID, creds.wifiPassword)) {
    Serial.println("WiFi unavailable (continuing offline)");
  } else {
    Serial.println("WiFi initialized");
  }


  // Serial.println("\nStarting connection to server...");
  // if (!authenticate(client, creds.serverURL, creds.username, creds.password)) {
  //   return;
  // }
  // download_cover_art(client, "kGZp3vq2SYBTzsxcBVSzZk", "");
  // download_track(client, "kGZp3vq2SYBTzsxcBVSzZk", "");
  // get_songs(client, "5kZsGy7KsvQTgWItyY7Ziy", nullptr, 0);
  // get_albums(client, "6LWaVXnRB2w3vKXnrMr5Dd", nullptr, 0);
}

void loop() {

  play_track();
  // tft.invertDisplay( false ); // Where i is true or false
 
  // tft.fillScreen(TFT_BLACK);
  // tft.drawRect(0, 0, tft.width(), tft.height(), TFT_GREEN);

  // tft.setCursor(0, 4, 4);

  // tft.setTextColor(TFT_WHITE);
  // tft.println(" Invert OFF\n");

  // tft.println(" White text");
  
  // tft.setTextColor(TFT_RED);
  // tft.println(" Red text");
  
  // tft.setTextColor(TFT_GREEN);
  // tft.println(" Green text");
  
  // tft.setTextColor(TFT_BLUE);
  // tft.println(" Blue text");

  // delay(200);


}

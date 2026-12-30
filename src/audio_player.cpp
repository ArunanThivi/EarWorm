#include <Arduino.h>
#include <ESP32I2SAudio.h>
#include <BackgroundAudio.h>
#include <playlist_manager.h>


#define DAC_WSEL 14
#define DAC_DIN 15
#define DAC_BCLK 8


ESP32I2SAudio audio = ESP32I2SAudio(DAC_BCLK, DAC_WSEL, DAC_DIN);
BackgroundAudioMP3 mp3 = BackgroundAudioMP3(audio);

bool _paused;
bool _repeat;
bool _fileOpen;
track* _track;
uint32_t _position;

uint8_t filebuf[512];

File32 song;

bool init_player() {

    Serial.println("Playlist Manager initialized");
    audio.begin();
    mp3.begin();

    if (build_playlist() < 0) {
        Serial.println("Error building playlist");
        return false;
    }
    Serial.println("Playlist built");
    _track = get_current_track();
    if (_track == nullptr) {
        return false;
    }
    Serial.println(_track->filepath);
    _paused = false;
    _repeat = false;
    _fileOpen = false;
    return true;

}


bool next_track() {
    track* next;
    if (_repeat) {
        next = get_current_track();
    } else {
        next = get_next_track();
    }
    if (!next) {
        Serial.println("Error getting next track");
        return false;
    }
    Serial.println(next->filepath);
    song.close();
    _fileOpen = false;
    _track = next;
    return true;
}

bool prev_track() {
    track* prev;
    if (_repeat) {
        prev = get_current_track();
    } else {
        prev = get_prev_track();
    } 
    if (!prev) {
        Serial.println("Error getting previous track");
        return false;
    }
    song.close();
    _fileOpen = false;
    _track = prev;
    return true;
}

bool play_track() {
    if (_paused) {
        return false;
    }
    if (!_fileOpen) {
        if (_track == nullptr || _track->filepath[0] == '\0') {
            Serial.println("No Track Found");
            _paused = true;
            return false;
        }
        song = sd.open(_track->filepath, FILE_READ);

        if (!song) {
            Serial.print("Failed to open track: ");
            Serial.println(_track->filepath);
            _paused = true;
            return false;
        }
        _position = 0;
        _fileOpen = true;
    }

    if (song && mp3.availableForWrite() > 512) {
        int len = song.read(filebuf, 512);
        if (len < 0) {
            Serial.print("Error reading track: ");
            Serial.println(_track->filepath);
            song.close();
            _fileOpen = false;
            return false;
        }
        
        if (len > 0) {
            mp3.write(filebuf, len);
            _position += len;
        }
        if (len < 512) {
            song.close();
            _fileOpen = false;
            next_track();
        }
    } else {
        delay(1);
    }
    return true;
}

void pause_track() {
    _paused = true;
}

void resume_track() {
    _paused = false;
}

void set_repeat_single(bool enable) {
    _repeat = enable;
    return;
}

bool is_repeat_single() {
    return _repeat; 
}

bool is_playing() {
    return !_paused && _fileOpen;
}

uint32_t get_playback_position() {
    return _position;
}

uint32_t get_track_duration() {
    
    return _track->duration;
}
#include <Arduino.h>
#include <SdFat.h>

extern SdFat sd;

struct track {
    char id[24];
    char filepath[128];
    uint32_t duration;
};

bool init_playlist_manager();

int build_playlist();

String get_active_genre();

void set_active_genre(String genre);

track* get_prev_track();

track* get_current_track();

track* get_next_track();
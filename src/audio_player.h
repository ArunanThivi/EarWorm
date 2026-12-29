#include <Arduino.h>

bool init_player();

bool play_track();

void pause_track();

void resume_track();

bool next_track();

bool prev_track();

void set_repeat_single(bool enable);

bool is_repeat_single();

bool is_playing();

uint32_t get_playback_position();

uint32_t get_track_duration();
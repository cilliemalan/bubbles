#pragma once

// The best score, kept on this device between runs.
int loadBestScore();
void saveBestScore(int score);

// Whether the player has muted the sounds, kept the same way.
bool loadMuted();
void saveMuted(bool muted);

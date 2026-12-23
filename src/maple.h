#pragma once

#include <stdbool.h>

// core 0, Maple paused or not started: rebuild every reply from the current settings
void mapleInitReplies(void);

// core 1's whole job: receive, dispatch and answer Maple requests forever
void mapleCore1Entry(void);

// core 0: ask core 1 to park; it finishes the current exchange first. Poll
// mapleIsPaused() before touching settings or anything core 1 reads
void mapleRequestPause(void);
bool mapleIsPaused(void);

// core 0: let core 1 continue; everything written while paused is visible to it
void mapleResume(void);

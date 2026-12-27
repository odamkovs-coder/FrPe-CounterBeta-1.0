#pragma once
#include "Counter.hpp"
Preferences& preferences();
void loadPreferences();
void savePreferences();
Counter& sessionCounter();
void applyPreferences(Preferences const& p);

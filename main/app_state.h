// Gemeinsamer Zustand zwischen Render-Schleife (main.cpp) und Webinterface/Serial.
// Nur einfache Werte, die Render-Schleife liest sie ohne Sperre und ohne Heap.
#pragma once
#include <stdint.h>
#include "tree_anim.h"

struct AppState
{
    volatile uint8_t brightness;     // 0..255, wirkt im naechsten Frame
    volatile bool brightnessDirty;   // von Web gesetzt, von main.cpp zurueckgesetzt
    TreeAnim* anim;
};

extern AppState g_app;

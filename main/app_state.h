// Gemeinsamer Zustand zwischen Render-Schleife (main.cpp) und Webinterface/Serial.
// Nur einfache Werte, die Render-Schleife liest sie ohne Sperre und ohne Heap.
#pragma once
#include <stdint.h>
#include "tree_anim.h"

enum : uint8_t { MOTIF_TREE = 0, MOTIF_FIRE = 1 };

struct AppState
{
    volatile uint8_t brightness;     // 0..255, wirkt im naechsten Frame
    volatile bool brightnessDirty;   // von Web gesetzt, von main.cpp zurueckgesetzt
    TreeAnim* anim;
    volatile uint8_t motif;          // MOTIF_TREE oder MOTIF_FIRE
    volatile bool flip;              // Bild um 180 Grad drehen
};

extern AppState g_app;

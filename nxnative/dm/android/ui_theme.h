// Android port: the front end's design tokens (docs/superpowers/specs/2026-11-17-material-ui-screens-design.md).
// Colours are straight-alpha RGBA; sizes are fractions of the window's height, as the overlay draws in window pixels and never reads density.
// The C_* names are what the existing panel code calls these colours: they stay so a restyle can move screen by screen.
#pragma once
#include <stdint.h>

#define UI_SURFACE ((const uint8_t[4]){14, 14, 20, 236})     // the sheet behind a panel
#define UI_CONTAINER ((const uint8_t[4]){29, 29, 36, 255})   // a card or a row inside it
#define UI_OUTLINE ((const uint8_t[4]){58, 58, 68, 255})     // dividers, card borders
#define UI_ON ((const uint8_t[4]){255, 255, 255, 255})       // text and icons on a surface
#define UI_ON_VARIANT ((const uint8_t[4]){200, 200, 210, 255})   // supporting text, quiet icons
#define UI_ACCENT ((const uint8_t[4]){255, 60, 142, 255})    // the design canvas's accent: the one filled element of a screen
#define UI_ERROR ((const uint8_t[4]){255, 64, 48, 255})      // a failure, and the notice that stops a start
#define UI_OFF ((const uint8_t[4]){80, 80, 92, 255})         // an off switch's track, a segmented control's rest
#define UI_KNOB_OFF ((const uint8_t[4]){215, 215, 222, 255}) // an off switch's knob
#define UI_STATE ((const uint8_t[4]){255, 255, 255, 30})     // the 12% state layer under a pressed or focused row (C_HI's old value)

#define UI_R_SHEET 0.06f   // a sheet's corner, of the window's height
#define UI_R_ROW 0.02f     // a row's corner
#define UI_H_TITLE 0.034f  // a title's cap height, of the window's height
#define UI_H_BODY 0.022f   // body text's
#define UI_H_LABEL 0.019f  // labels and supporting text's

// the panel code's names for the same colours
#define C_WHITE UI_ON
#define C_ACCENT UI_ACCENT
#define C_HOT UI_ERROR
#define C_BG UI_SURFACE
#define C_DIM UI_ON_VARIANT
#define C_OFF UI_OFF
#define C_KNOB_OFF UI_KNOB_OFF

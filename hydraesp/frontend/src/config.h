#pragma once

/*
 * Compile-time options for the overlay.
 * Runtime game offsets live in the backend config.ini, not here.
 */

#define HYDRA_MAX_PLAYERS 32

/* UDP port, must match general.port in the backend config.ini. */
#define HYDRA_PORT 8080

/* Thickness of the ESP boxes, in points. */
#define ESP_LINE_WIDTH 1.5f

/* Hide the overlay from screen recordings (secure UITextField trick). */
#define HIDE_OVERLAY_FROM_CAPTURE 1

/*
 * SpringBoard is portrait internally; the game is landscape.
 *   -M_PI_2 = landscape right (home button / camera on the right)
 *    M_PI_2 = landscape left
 */
#define OVERLAY_ROTATION (-M_PI_2)

/* Set to 1 if boxes appear mirrored on your iPad. */
#define MIRROR_X 0

/* Draw a filled health bar instead of only the box color. */
#define DRAW_HEALTH_BAR 1

/*
 * oiia_cat.h - OIIA OIIA Spinning-Cat Easter Egg (ASCII, Terminal, mit Ton)
 *
 * Dateien:
 *   oiia_cat.h        - diese Datei
 *   oiia_cat.c        - Animation, Ton-Wiedergabe, Tastatur
 *   oiia_cat_sound.c  - eingebetteter Song + Zeiten der Musik-Abschnitte
 *
 * Einbinden:
 *     #include "oiia_cat.h"
 *     ...
 *     if (strcmp(eingabe, "oiia") == 0)
 *         oiia_cat_run();
 *
 * Ablauf:
 *   - Der Song startet, die Katze steht von vorne still da.
 *   - Sobald Musik laeuft, dreht sie sich.
 *   - Macht die Musik eine Pause, steht sie sofort wieder auf dem Startbild.
 *   - Geht die Musik weiter, dreht sie wieder.
 *   - Am Songende beginnt alles von vorne.
 *   - Mit [Enter] wird das Easter Egg beendet.
 *
 * Laeuft im alternativen Terminal-Bildschirm: die Ausgabe des Hauptprogramms
 * ist danach unveraendert wieder sichtbar.
 *
 * Kompilieren:
 *   Windows (MinGW): ... oiia_cat.c oiia_cat_sound.c -lwinmm
 *   Windows (MSVC) : winmm wird automatisch gelinkt
 *   Linux / macOS  : ... oiia_cat.c oiia_cat_sound.c
 *                    (Ton ueber afplay / paplay / pw-play / aplay / ffplay)
 *
 * Optionen:
 *   -DOIIA_CAT_NO_SOUND  ohne Ton und ohne oiia_cat_sound.c (dreht durchgehend)
 *   -DOIIA_CAT_SYNC_MS=n Verzoegerung Bild gegenueber Ton in ms anpassen
 */
#ifndef OIIA_CAT_H
#define OIIA_CAT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Startet das Easter Egg und laeuft, bis Enter gedrueckt wird. */
void oiia_cat_run(void);

/* Wie oben, mit eigener Zeit pro Drehbild in ms (Standard 45,
 * kleiner = schnellere Drehung). */
void oiia_cat_run_ex(int frame_ms);

#ifdef __cplusplus
}
#endif

#endif /* OIIA_CAT_H */

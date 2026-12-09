/*------------------------------------------------------------------------------
R_FARBDECODIERER.h
Program to calculate the resistance or colorrings of resistors.
Autoren: Gian-Luca Lüthi, Tobias Horvath, Nicola Blaser
Company: FHGR
Version: 0.3
Date: 09.12.2026
Changelog:
0.1 09.12.2026 First Version
0.2 09.12.2026 Vereinfacht: nur 4-Ring-Widerstaende, 3 Funktionen
0.3 09.12.2026 Easter Eggs
------------------------------------------------------------------------------*/

/*==============================================================================
  SCHNITTSTELLE FUER DIE MAIN-GRUPPE

  Einbinden:   #include "R_FARBDECODIERER.h"
  Mitbauen:    R_FARBDECODIERER.c zum Projekt / zur CMakeLists hinzufuegen

  Am einfachsten:  rf_starten();   -> fragt alles selber ab, fertig.

  Gilt fuer 4-Ring-Widerstaende:  Ziffer | Ziffer | Multiplikator | Toleranz
  Farben immer klein geschrieben:
      schwarz braun rot orange gelb gruen blau violett grau weiss gold silber
==============================================================================*/

#ifndef R_FARBDECODIERER_H
#define R_FARBDECODIERER_H

/*------------------------------------------------------------------------------
  rf_starten
  Interaktiver Teil: Die Benutzerin / der Benutzer gibt entweder Farben oder
  einen Wert ein, das Programm erkennt selbst, was es ist, und rechnet um.
  Mit "ende" geht es zurueck ins aufrufende Programm (euer main).

  Parameter:  keine
  Rueckgabe:  keine

  Beispiel:   rf_starten();
------------------------------------------------------------------------------*/
void rf_starten(void);

/*------------------------------------------------------------------------------
  rf_farben_zu_ohm
  Rechnet Farbringe in einen Widerstandswert um.

  Parameter:  farben  Text mit mind. 3 Farben, durch Leerzeichen getrennt.
                      Der 4. Ring (Toleranz) darf fehlen und wird ignoriert.
  Rueckgabe:  Widerstand in Ohm, oder -1 bei ungueltiger Eingabe

  Beispiel:   double r = rf_farben_zu_ohm("gelb violett rot gold");
              -> r = 4700.0
------------------------------------------------------------------------------*/
double rf_farben_zu_ohm(const char *farben);

/*------------------------------------------------------------------------------
  rf_ohm_zu_farben
  Rechnet einen Widerstandswert in die 4 Farbringe um (Toleranz immer gold).
  Der Wert wird auf 2 gueltige Stellen gerundet (z.B. 4750 -> 4800).

  Parameter:  ohm     Widerstand in Ohm, erlaubt: 0.1 bis 99'000'000'000
  Rueckgabe:  Text mit den Farben, oder NULL wenn der Wert ausserhalb liegt.
              Achtung: Der Text wird beim naechsten Aufruf ueberschrieben.

  Beispiel:   printf("%s\n", rf_ohm_zu_farben(4700));
              -> "gelb violett rot gold"
------------------------------------------------------------------------------*/
const char *rf_ohm_zu_farben(double ohm);

#endif /* R_FARBDECODIERER_H */

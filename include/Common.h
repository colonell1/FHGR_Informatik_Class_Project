#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

// Farben / Quit
void farbe(int code);
extern int ausstieg_angefordert;

int  ist_quit(const char *str);
void lese_string_sicher(char *buffer);

// Eingaben sicher lesen
void lese_domaene_sicher(char *buffer);
int  lese_ganzzahl_sicher(int min, int max);
int  lese_array_sicher(double arr[], int n);

// Mengen-Utilities
int  enthaelt(double arr[], int n, double val);
void drucke_menge(double arr[], int n);

#endif
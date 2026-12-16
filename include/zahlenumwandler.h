#ifndef ZAHLENUMWANDLER_H
#define ZAHLENUMWANDLER_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_BITS 64

/* Wandelt eine vorzeichenlose Dezimalzahl in ein Array mit bit_count Bits um.
 * Index 0 = MSB (hoechstwertiges Bit), Index bit_count - 1 = LSB.
 * Gibt true bei Erfolg zurueck, false bei ungueltiger Bitbreite oder Overflow. */
bool to_binary(unsigned int number, int *bits, size_t bit_count);

/* Wandelt ein Bit-Array der Laenge bit_count in eine Dezimalzahl um.
 * Gibt true bei Erfolg zurueck, false bei ungueltigen Parametern oder Bitwerten != 0/1. */
bool to_decimal(const int *bits, size_t bit_count, unsigned int *result);

/* Gibt ein Bit-Array auf der Konsole aus (optional mit Leerzeichen nach 4 Bits). */
void print_binary(const int *bits, size_t bit_count, bool group_nibbles);

/* Grundrechenarten auf Basis von Binaerzahlen:
 * Wandelt a und b zuerst via to_decimal in Dezimalzahlen um, rechnet dort
 * und schreibt das Ergebnis (falls passend) als Binaerzahl in out_bits. */
bool bin_add(const int *a, const int *b, size_t bit_count, int *out_bits);
bool bin_sub(const int *a, const int *b, size_t bit_count, int *out_bits);
bool bin_mul(const int *a, const int *b, size_t bit_count, int *out_bits);
bool bin_div(const int *a, const int *b, size_t bit_count, int *out_bits, int *out_remainder);

/* Startet eine Schleife, in der der Benutzer eine Funktionsnummer eingibt
 * und die jeweilige Funktion per switch-case aufgerufen wird. */
void zahlenumwandler_menu(void);

#endif /* ZAHLENUMWANDLER_H */
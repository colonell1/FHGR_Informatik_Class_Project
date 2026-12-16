#include <stdio.h>
#include "../include/zahlenumwandler.h"

typedef enum {
    OPT_EXIT = 0,
    OPT_TO_BINARY = 1,
    OPT_TO_DECIMAL = 2,
    OPT_ADD = 3,
    OPT_SUB = 4,
    OPT_MUL = 5,
    OPT_DIV = 6
} MenuOption;

static bool valid_params(const int *bits, size_t bit_count) {
    return bits != NULL && bit_count > 0 && bit_count <= MAX_BITS;
}

static bool has_valid_bit_values(const int *bits, size_t bit_count) {
    for (size_t i = 0; i < bit_count; i++) {
        if (bits[i] != 0 && bits[i] != 1) {
            return false;
        }
    }
    return true;
}

bool to_binary(unsigned int number, int *bits, size_t bit_count) {
    if (!valid_params(bits, bit_count)) {
        return false;
    }

    if (bit_count < sizeof(unsigned int) * 8) {
        unsigned int max_val = (1u << bit_count) - 1u;
        if (number > max_val) {
            return false;
        }
    }

    for (size_t i = 0; i < bit_count; i++) {
        size_t shift = (bit_count - 1) - i;
        bits[i] = (int)((number >> shift) & 1u);
    }

    return true;
}

bool to_decimal(const int *bits, size_t bit_count, unsigned int *result) {
    if (!valid_params(bits, bit_count) || result == NULL) {
        return false;
    }
    if (!has_valid_bit_values(bits, bit_count)) {
        return false;
    }

    unsigned int value = 0;
    for (size_t i = 0; i < bit_count; i++) {
        value = (value << 1) | (unsigned int)bits[i];
    }

    *result = value;
    return true;
}

void print_binary(const int *bits, size_t bit_count, bool group_nibbles) {
    if (!valid_params(bits, bit_count)) {
        return;
    }

    for (size_t i = 0; i < bit_count; i++) {
        putchar(bits[i] ? '1' : '0');
        if (group_nibbles && ((i + 1) % 4 == 0) && (i + 1 < bit_count)) {
            putchar(' ');
        }
    }
    putchar('\n');
}

bool bin_add(const int *a, const int *b, size_t bit_count, int *out_bits) {
    if (!valid_params(a, bit_count) || !valid_params(b, bit_count) || !valid_params(out_bits, bit_count)) {
        return false;
    }

    unsigned int dec_a = 0, dec_b = 0;
    if (!to_decimal(a, bit_count, &dec_a) || !to_decimal(b, bit_count, &dec_b)) {
        return false;
    }

    return to_binary(dec_a + dec_b, out_bits, bit_count);
}

bool bin_sub(const int *a, const int *b, size_t bit_count, int *out_bits) {
    if (!valid_params(a, bit_count) || !valid_params(b, bit_count) || !valid_params(out_bits, bit_count)) {
        return false;
    }

    unsigned int dec_a = 0, dec_b = 0;
    if (!to_decimal(a, bit_count, &dec_a) || !to_decimal(b, bit_count, &dec_b)) {
        return false;
    }

    if (dec_a < dec_b) {
        return false;
    }

    return to_binary(dec_a - dec_b, out_bits, bit_count);
}

bool bin_mul(const int *a, const int *b, size_t bit_count, int *out_bits) {
    if (!valid_params(a, bit_count) || !valid_params(b, bit_count) || !valid_params(out_bits, bit_count)) {
        return false;
    }

    unsigned int dec_a = 0, dec_b = 0;
    if (!to_decimal(a, bit_count, &dec_a) || !to_decimal(b, bit_count, &dec_b)) {
        return false;
    }

    return to_binary(dec_a * dec_b, out_bits, bit_count);
}

bool bin_div(const int *a, const int *b, size_t bit_count, int *out_bits, int *out_remainder) {
    if (!valid_params(a, bit_count) || !valid_params(b, bit_count) || !valid_params(out_bits, bit_count)) {
        return false;
    }

    unsigned int dec_a = 0, dec_b = 0;
    if (!to_decimal(a, bit_count, &dec_a) || !to_decimal(b, bit_count, &dec_b)) {
        return false;
    }

    if (dec_b == 0) {
        return false;
    }

    unsigned int quotient = dec_a / dec_b;
    unsigned int remainder = dec_a % dec_b;

    if (out_remainder != NULL) {
        if (!to_binary(remainder, out_remainder, bit_count)) {
            return false;
        }
    }

    return to_binary(quotient, out_bits, bit_count);
}

static void clear_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Restliche Zeichen der Zeile verwerfen */
    }
}

static bool prompt_bit_count(size_t *bit_count) {
    size_t bits = 0;
    printf("Bitzahl eingeben (1-%d): ", MAX_BITS);
    if (scanf("%zu", &bits) != 1 || bits == 0 || bits > MAX_BITS) {
        clear_stdin_line();
        printf("Ungueltige Bitzahl.\n");
        return false;
    }
    clear_stdin_line();
    *bit_count = bits;
    return true;
}

static bool prompt_binary_array(const char *label, size_t bit_count, int *bits) {
    char buffer[MAX_BITS + 16];
    printf("%s (%zu Bits, z.B. 00001010): ", label, bit_count);
    if (scanf("%79s", buffer) != 1) {
        clear_stdin_line();
        return false;
    }
    clear_stdin_line();

    size_t len = 0;
    while (buffer[len] != '\0') {
        len++;
    }
    if (len != bit_count) {
        printf("Fehler: Es werden genau %zu Bits erwartet.\n", bit_count);
        return false;
    }

    for (size_t i = 0; i < bit_count; i++) {
        if (buffer[i] == '0') {
            bits[i] = 0;
        } else if (buffer[i] == '1') {
            bits[i] = 1;
        } else {
            printf("Fehler: Nur '0' und '1' sind erlaubt.\n");
            return false;
        }
    }
    return true;
}

static bool prompt_two_binaries(size_t bit_count, int *a, int *b) {
    return prompt_binary_array("Erste Binaerzahl a", bit_count, a) &&
           prompt_binary_array("Zweite Binaerzahl b", bit_count, b);
}

void zahlenumwandler_menu(void) {
    int choice = -1;
    bool running = true;

    while (running) {
        printf("\n=== ZAHLENUMWANDLER ===\n");
        printf("1: Dezimal -> Binaer (to_binary)\n");
        printf("2: Binaer -> Dezimal (to_decimal)\n");
        printf("3: Addition (bin_add)\n");
        printf("4: Subtraktion (bin_sub)\n");
        printf("5: Multiplikation (bin_mul)\n");
        printf("6: Division (bin_div)\n");
        printf("0: Beenden\n");
        printf("Auswahl: ");

        if (scanf("%d", &choice) != 1) {
            clear_stdin_line();
            printf("Ungueltige Eingabe. Bitte eine Zahl eingeben.\n");
            continue;
        }
        clear_stdin_line();

        switch ((MenuOption)choice) {
            case OPT_TO_BINARY: {
                size_t bit_count = 0;
                unsigned int number = 0;
                int bits[MAX_BITS] = {0};

                if (prompt_bit_count(&bit_count)) {
                    printf("Dezimalzahl eingeben: ");
                    if (scanf("%u", &number) == 1) {
                        clear_stdin_line();
                        if (to_binary(number, bits, bit_count)) {
                            printf("Binaer: ");
                            print_binary(bits, bit_count, true);
                        } else {
                            printf("Fehler: Zahl passt nicht in %zu Bits.\n", bit_count);
                        }
                    } else {
                        clear_stdin_line();
                        printf("Ungueltige Eingabe.\n");
                    }
                }
                break;
            }

            case OPT_TO_DECIMAL: {
                size_t bit_count = 0;
                int bits[MAX_BITS] = {0};
                unsigned int dec = 0;

                if (prompt_bit_count(&bit_count) && prompt_binary_array("Binaerzahl", bit_count, bits)) {
                    if (to_decimal(bits, bit_count, &dec)) {
                        printf("Dezimal: %u\n", dec);
                    } else {
                        printf("Umwandlung fehlgeschlagen.\n");
                    }
                }
                break;
            }

            case OPT_ADD: {
                size_t bit_count = 0;
                int a[MAX_BITS] = {0}, b[MAX_BITS] = {0}, res[MAX_BITS] = {0};
                unsigned int dec = 0;

                if (prompt_bit_count(&bit_count) && prompt_two_binaries(bit_count, a, b)) {
                    if (bin_add(a, b, bit_count, res) && to_decimal(res, bit_count, &dec)) {
                        printf("Ergebnis (%u): ", dec);
                        print_binary(res, bit_count, true);
                    } else {
                        printf("Addition fehlgeschlagen (z.B. Overflow).\n");
                    }
                }
                break;
            }

            case OPT_SUB: {
                size_t bit_count = 0;
                int a[MAX_BITS] = {0}, b[MAX_BITS] = {0}, res[MAX_BITS] = {0};
                unsigned int dec = 0;

                if (prompt_bit_count(&bit_count) && prompt_two_binaries(bit_count, a, b)) {
                    if (bin_sub(a, b, bit_count, res) && to_decimal(res, bit_count, &dec)) {
                        printf("Ergebnis (%u): ", dec);
                        print_binary(res, bit_count, true);
                    } else {
                        printf("Subtraktion fehlgeschlagen (z.B. a < b).\n");
                    }
                }
                break;
            }

            case OPT_MUL: {
                size_t bit_count = 0;
                int a[MAX_BITS] = {0}, b[MAX_BITS] = {0}, res[MAX_BITS] = {0};
                unsigned int dec = 0;

                if (prompt_bit_count(&bit_count) && prompt_two_binaries(bit_count, a, b)) {
                    if (bin_mul(a, b, bit_count, res) && to_decimal(res, bit_count, &dec)) {
                        printf("Ergebnis (%u): ", dec);
                        print_binary(res, bit_count, true);
                    } else {
                        printf("Multiplikation fehlgeschlagen (z.B. Overflow).\n");
                    }
                }
                break;
            }

            case OPT_DIV: {
                size_t bit_count = 0;
                int a[MAX_BITS] = {0}, b[MAX_BITS] = {0}, q[MAX_BITS] = {0}, r[MAX_BITS] = {0};
                unsigned int dec_q = 0, dec_r = 0;

                if (prompt_bit_count(&bit_count) && prompt_two_binaries(bit_count, a, b)) {
                    if (bin_div(a, b, bit_count, q, r) &&
                        to_decimal(q, bit_count, &dec_q) &&
                        to_decimal(r, bit_count, &dec_r)) {
                        printf("Quotient (%u): ", dec_q);
                        print_binary(q, bit_count, true);
                        printf("Rest     (%u): ", dec_r);
                        print_binary(r, bit_count, true);
                    } else {
                        printf("Division fehlgeschlagen (z.B. Division durch 0).\n");
                    }
                }
                break;
            }

            case OPT_EXIT:
                running = false;
                break;

            default:
                printf("Ungueltige Auswahl.\n");
                break;
        }
    }
}
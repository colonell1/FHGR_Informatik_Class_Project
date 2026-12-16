#ifndef SOFORT_QUIZ_H
#define SOFORT_QUIZ_H

typedef struct {
    const char *text;
    const char *a;
    const char *b;
    const char *c;
    char richtig;
} Frage;

void infomartik_ubungTest(void);

#endif /* SOFORT_QUIZ_H */

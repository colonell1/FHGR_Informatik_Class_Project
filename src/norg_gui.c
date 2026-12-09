#define UNICODE
#define _UNICODE

#include <windows.h>
#include <wchar.h>
#include <string.h>

#include "../include/norg_gui.h"

typedef enum {
    ANSWER_TEXT,
    ANSWER_CHOICE
} AnswerMode;

typedef enum {
    GRAPHIC_NONE,
    GRAPHIC_SERIES,
    GRAPHIC_CAPACITOR,
    GRAPHIC_RC,
    GRAPHIC_LED,
    GRAPHIC_RECTIFIER,
    GRAPHIC_DIVIDER
} Graphic;

typedef struct {
    const wchar_t *question;
    AnswerMode mode;
    const wchar_t *choices[4];
    int choiceCount;
    int correctChoice;
    const wchar_t *answer;
    const wchar_t *acceptedAnswers[4];
    Graphic graphic;
} Task;

typedef struct {
    int selectedChoice;
    wchar_t textAnswer[128];
    BOOL validated;
    BOOL correct;
} TaskState;

static const Task tasks[] = {
    {
        L"An einem Widerstand von 4 kOhm liegen 12 V an. Wie gross ist der Strom?",
        ANSWER_TEXT, { NULL }, 0, -1, L"3 mA",
        { L"3ma", L"0.003a", L"0,003a", L"3" }, GRAPHIC_NONE
    },
    {
        L"Durch einen Leiter fliesst 4 Sekunden lang ein Strom von 0.5 A. Welche Ladungsmenge fliesst vorbei?",
        ANSWER_CHOICE, { L"0.125 C", L"2 C", L"4.5 C", L"8 C" },
        4, 1, L"2 C", { NULL }, GRAPHIC_NONE
    },
    {
        L"Bei einer Serienschaltung ist die Stromstaerke durch alle Bauteile gleich.",
        ANSWER_CHOICE, { L"Richtig", L"Falsch" },
        2, 0, L"Richtig", { NULL }, GRAPHIC_NONE
    },
    {
        L"Die Quelle liefert 6 V. Beide Widerstaende haben je 1 kOhm und sind in Serie. Wie gross ist der Gesamtstrom?",
        ANSWER_TEXT, { NULL }, 0, -1, L"3 mA",
        { L"3ma", L"0.003a", L"0,003a", L"3" }, GRAPHIC_SERIES
    },
    {
        L"An einem Widerstand von 2 kOhm liegen 10 V an. Welche Leistung wird umgesetzt?",
        ANSWER_CHOICE, { L"5 mW", L"20 mW", L"50 mW", L"200 mW" },
        4, 2, L"50 mW", { NULL }, GRAPHIC_NONE
    },
    {
        L"Ein Kondensator mit 10 uF wird auf 5 V geladen. Welche Ladung speichert er?",
        ANSWER_TEXT, { NULL }, 0, -1, L"50 uC",
        { L"50uc", L"0.00005c", L"0,00005c", L"50" }, GRAPHIC_NONE
    },
    {
        L"Ein idealer Kondensator hat eine feste Kapazitaet, die unabhaengig von seiner gespeicherten Ladung ist.",
        ANSWER_CHOICE, { L"Richtig", L"Falsch" },
        2, 0, L"Richtig", { NULL }, GRAPHIC_NONE
    },
    {
        L"Durch den Kondensator fliesst 10 ms lang ein Strom von 10 mA. Seine Kapazitaet betraegt 20 uF. Welche Spannung liegt danach an?",
        ANSWER_TEXT, { NULL }, 0, -1, L"5 V",
        { L"5v", L"5", NULL }, GRAPHIC_CAPACITOR
    },
    {
        L"Zwei Kondensatoren zu je 10 uF werden parallel geschaltet. Wie gross ist die Gesamtkapazitaet?",
        ANSWER_CHOICE, { L"5 uF", L"10 uF", L"20 uF", L"100 uF" },
        4, 2, L"20 uF", { NULL }, GRAPHIC_NONE
    },
    {
        L"Nach dem Aufladen fliesst in einem idealen Gleichstromkreis weiterhin Strom durch den Kondensator.",
        ANSWER_CHOICE, { L"Richtig", L"Falsch" },
        2, 1, L"Falsch", { NULL }, GRAPHIC_RC
    },
    {
        L"Wie verhaelt sich eine ideale Diode in Durchlassrichtung?",
        ANSWER_CHOICE, { L"Wie ein geschlossener Schalter", L"Wie ein offener Schalter",
                         L"Wie eine Spannungsquelle", L"Wie ein Kondensator" },
        4, 0, L"Wie ein geschlossener Schalter", { NULL }, GRAPHIC_NONE
    },
    {
        L"An einer typischen Siliziumdiode fallen in Durchlassrichtung ungefaehr 0.7 V ab.",
        ANSWER_CHOICE, { L"Richtig", L"Falsch" },
        2, 0, L"Richtig", { NULL }, GRAPHIC_NONE
    },
    {
        L"Eine LED hat eine Durchlassspannung von 2 V. Sie liegt mit einem 300-Ohm-Widerstand an 5 V. Wie gross ist der Strom?",
        ANSWER_TEXT, { NULL }, 0, -1, L"10 mA",
        { L"10ma", L"0.01a", L"0,01a", L"10" }, GRAPHIC_LED
    },
    {
        L"Der linke Anschluss der Wechselquelle ist positiv. Welche Spannung entsteht am Lastwiderstand?",
        ANSWER_CHOICE, { L"Positive Spannung", L"Negative Spannung",
                         L"Immer genau 0 V", L"Eine konstante Wechselspannung" },
        4, 0, L"Positive Spannung (ein positiver Spannungspuls)", { NULL },
        GRAPHIC_RECTIFIER
    },
    {
        L"Ein Spannungsteiler liegt an 10 V. Oben sind 2 kOhm, unten 3 kOhm. Welche Spannung liegt ueber dem unteren Widerstand?",
        ANSWER_TEXT, { NULL }, 0, -1, L"6 V",
        { L"6v", L"6", NULL }, GRAPHIC_DIVIDER
    }
};

enum {
    TASK_COUNT = sizeof(tasks) / sizeof(tasks[0]),
    TASKS_PER_TOPIC = 5,
    CONTROL_TITLE = 100,
    CONTROL_QUESTION,
    CONTROL_FEEDBACK,
    CONTROL_ANSWER_EDIT,
    CONTROL_CHOICE_0,
    CONTROL_CHOICE_1,
    CONTROL_CHOICE_2,
    CONTROL_CHOICE_3,
    CONTROL_PREVIOUS,
    CONTROL_NEXT,
    CONTROL_VALIDATE,
    CONTROL_CLOSE
};

static const wchar_t *topicNames[] = {
    L"Grundlagen und Widerstaende",
    L"Ladung und Kondensatoren",
    L"Dioden und Schaltungen"
};

static HWND mainWindow;
static HWND titleControl;
static HWND questionControl;
static HWND feedbackControl;
static HWND answerEdit;
static HWND choiceControls[4];
static HWND previousButton;
static HWND nextButton;
static HWND validateButton;
static HWND closeButton;
static HFONT controlFont;
static int currentTopic;
static int currentTask;
static TaskState taskStates[TASK_COUNT];
static BOOL loadingTask;

static void append_text(wchar_t *destination, size_t capacity,
                        const wchar_t *text)
{
    size_t length = wcslen(destination);
    if (length < capacity - 1) {
        wcsncat(destination, text, capacity - length - 1);
    }
}

static void set_control_font(HWND control)
{
    SendMessageW(control, WM_SETFONT, (WPARAM)controlFont, TRUE);
}

static HWND create_control(DWORD exStyle, const wchar_t *className,
                           const wchar_t *text, DWORD style, int id)
{
    HWND control = CreateWindowExW(
        exStyle, className, text,
        WS_CHILD | style,
        0, 0, 0, 0,
        mainWindow, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    if (control != NULL) {
        set_control_font(control);
    }
    return control;
}

static void create_controls(void)
{
    titleControl = create_control(0, L"STATIC", L"", WS_VISIBLE | SS_LEFT,
                                  CONTROL_TITLE);
    questionControl = create_control(0, L"STATIC", L"",
                                     WS_VISIBLE | SS_LEFT, CONTROL_QUESTION);
    feedbackControl = create_control(0, L"STATIC", L"",
                                     WS_VISIBLE | SS_LEFT | WS_GROUP,
                                     CONTROL_FEEDBACK);
    answerEdit = create_control(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                ES_AUTOHSCROLL | WS_TABSTOP,
                                CONTROL_ANSWER_EDIT);
    for (int i = 0; i < 4; ++i) {
        DWORD style = BS_AUTORADIOBUTTON | WS_TABSTOP;
        if (i == 0) {
            style |= WS_GROUP;
        }
        choiceControls[i] = create_control(0, L"BUTTON", L"", style,
                                           CONTROL_CHOICE_0 + i);
    }
    previousButton = create_control(0, L"BUTTON", L"< Zurueck",
                                    BS_PUSHBUTTON | WS_TABSTOP | WS_VISIBLE,
                                    CONTROL_PREVIOUS);
    nextButton = create_control(0, L"BUTTON", L"Weiter >",
                                BS_PUSHBUTTON | WS_TABSTOP | WS_VISIBLE,
                                CONTROL_NEXT);
    validateButton = create_control(0, L"BUTTON", L"Antwort pruefen",
                                    BS_DEFPUSHBUTTON | WS_TABSTOP | WS_VISIBLE,
                                    CONTROL_VALIDATE);
    closeButton = create_control(0, L"BUTTON", L"Schliessen",
                                 BS_PUSHBUTTON | WS_TABSTOP | WS_GROUP | WS_VISIBLE,
                                 CONTROL_CLOSE);
}

static void place_control(HWND control, int x, int y, int width, int height)
{
    SetWindowPos(control, NULL, x, y, width, height,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void update_layout(void)
{
    RECT client;
    int width;
    int height;
    int graphicHeight;
    int questionY;
    int answerY;
    int buttonY;
    int buttonWidth = 142;
    int gap = 14;
    int left = 32;

    if (mainWindow == NULL || titleControl == NULL) {
        return;
    }

    GetClientRect(mainWindow, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    graphicHeight = tasks[currentTask].graphic == GRAPHIC_NONE ? 0 : 194;
    questionY = graphicHeight > 0 ? 260 : 65;
    answerY = graphicHeight > 0 ? 330 : 190;
    buttonY = height - 58;

    place_control(titleControl, left, 20, width - left * 2, 28);
    place_control(questionControl, left, questionY, width - left * 2,
                  graphicHeight > 0 ? 58 : 100);
    place_control(answerEdit, left + 10, answerY, width - left * 2 - 20, 32);
    for (int i = 0; i < 4; ++i) {
        place_control(choiceControls[i], left + 10, answerY + i * 36,
                      width - left * 2 - 20, 32);
    }

    place_control(feedbackControl, left, height - 120, width - left * 2, 54);
    place_control(previousButton, left, buttonY, buttonWidth, 34);
    place_control(nextButton, left + buttonWidth + gap, buttonY, buttonWidth, 34);
    place_control(closeButton, width - left - buttonWidth, buttonY,
                  buttonWidth, 34);
    place_control(validateButton, width - left - buttonWidth * 2 - gap,
                  buttonY, buttonWidth, 34);
    RedrawWindow(mainWindow, NULL, NULL,
                 RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

static void set_feedback_for_state(void)
{
    TaskState *state = &taskStates[currentTask];
    wchar_t message[512];

    if (!state->validated) {
        SetWindowTextW(feedbackControl, L"");
        return;
    }

    if (state->correct) {
        wcscpy(message, L"Richtig! Musterloesung: ");
    } else {
        wcscpy(message, L"Noch nicht korrekt. Deine Eingabe: ");
        if (tasks[currentTask].mode == ANSWER_TEXT) {
            append_text(message, sizeof(message) / sizeof(message[0]),
                        state->textAnswer);
            append_text(message, sizeof(message) / sizeof(message[0]),
                        L" | Richtige Antwort: ");
        } else {
            append_text(message, sizeof(message) / sizeof(message[0]),
                        L"Richtige Antwort: ");
        }
    }
    append_text(message, sizeof(message) / sizeof(message[0]),
                tasks[currentTask].answer);
    SetWindowTextW(feedbackControl, message);
}

static void load_current_task(void)
{
    const Task *task = &tasks[currentTask];
    TaskState *state = &taskStates[currentTask];
    wchar_t title[256];
    wchar_t taskNumber[2];
    int topicTask = currentTask % TASKS_PER_TOPIC;

    title[0] = L'\0';
    taskNumber[0] = (wchar_t)(L'1' + topicTask);
    taskNumber[1] = L'\0';
    wcscpy(title, topicNames[currentTopic]);
    append_text(title, sizeof(title) / sizeof(title[0]), L"  -  Aufgabe ");
    append_text(title, sizeof(title) / sizeof(title[0]), taskNumber);
    append_text(title, sizeof(title) / sizeof(title[0]), L" von 5");
    SetWindowTextW(titleControl, title);
    SetWindowTextW(questionControl, task->question);

    loadingTask = TRUE;
    ShowWindow(answerEdit, task->mode == ANSWER_TEXT ? SW_SHOW : SW_HIDE);
    SetWindowTextW(answerEdit, state->textAnswer);
    for (int i = 0; i < 4; ++i) {
        if (i < task->choiceCount) {
            SetWindowTextW(choiceControls[i], task->choices[i]);
            SendMessageW(choiceControls[i], BM_SETCHECK,
                         i == state->selectedChoice ? BST_CHECKED : BST_UNCHECKED,
                         0);
            ShowWindow(choiceControls[i], SW_SHOW);
        } else {
            ShowWindow(choiceControls[i], SW_HIDE);
        }
    }
    loadingTask = FALSE;

    EnableWindow(previousButton, topicTask > 0);
    EnableWindow(nextButton, topicTask < TASKS_PER_TOPIC - 1);
    set_feedback_for_state();
    update_layout();
}

static void draw_line(HDC dc, int x1, int y1, int x2, int y2)
{
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
}

static void draw_resistor(HDC dc, int x1, int y, int x2, const wchar_t *label)
{
    int bodyStart = x1 + 18;
    int bodyEnd = x2 - 18;
    int segments = 8;
    int segmentWidth = (bodyEnd - bodyStart) / segments;
    int currentY = y;

    draw_line(dc, x1, y, bodyStart, y);
    for (int i = 0; i < segments; ++i) {
        int nextX = bodyStart + (i + 1) * segmentWidth;
        int nextY = (i % 2 == 0) ? y - 10 : y + 10;
        draw_line(dc, bodyStart + i * segmentWidth, currentY, nextX, nextY);
        currentY = nextY;
    }
    draw_line(dc, bodyEnd, y, x2, y);
    TextOutW(dc, bodyStart, y + 14, label, (int)wcslen(label));
}

static void draw_vertical_resistor(HDC dc, int x, int y1, int y2,
                                   const wchar_t *label)
{
    int bodyStart = y1 + 12;
    int bodyEnd = y2 - 12;
    int segments = 6;
    int segmentHeight = (bodyEnd - bodyStart) / segments;
    int currentX = x;

    draw_line(dc, x, y1, x, bodyStart);
    for (int i = 0; i < segments; ++i) {
        int nextY = bodyStart + (i + 1) * segmentHeight;
        int nextX = (i % 2 == 0) ? x - 10 : x + 10;
        draw_line(dc, currentX, bodyStart + i * segmentHeight, nextX, nextY);
        currentX = nextX;
    }
    draw_line(dc, x, bodyEnd, x, y2);
    TextOutW(dc, x + 23, (y1 + y2) / 2 - 8, label, (int)wcslen(label));
}

static void draw_battery(HDC dc, int x, int y, const wchar_t *label)
{
    draw_line(dc, x, y - 35, x, y - 10);
    draw_line(dc, x - 12, y - 10, x + 12, y - 10);
    draw_line(dc, x - 7, y, x + 7, y);
    draw_line(dc, x, y, x, y + 35);
    TextOutW(dc, x - 48, y + 42, label, (int)wcslen(label));
}

static void draw_graphic(HDC dc, const Task *task, int width)
{
    RECT panel = { 24, 53, width - 24, 245 };
    HBRUSH panelBrush = CreateSolidBrush(RGB(247, 249, 252));
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(41, 79, 116));
    HGDIOBJ oldBrush = SelectObject(dc, panelBrush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    int centerY = 135;

    FillRect(dc, &panel, panelBrush);
    Rectangle(dc, panel.left, panel.top, panel.right, panel.bottom);
    SetBkMode(dc, TRANSPARENT);

    switch (task->graphic) {
        case GRAPHIC_SERIES:
            draw_battery(dc, 115, centerY, L"6 V");
            draw_line(dc, 115, 100, 115, 82);
            draw_line(dc, 115, 82, 205, 82);
            draw_resistor(dc, 205, 82, 360, L"R1 = 1 kOhm");
            draw_line(dc, 360, 82, 470, 82);
            draw_resistor(dc, 470, 82, 625, L"R2 = 1 kOhm");
            draw_line(dc, 625, 82, 700, 82);
            draw_line(dc, 700, 82, 700, 175);
            draw_line(dc, 700, 175, 115, 175);
            draw_line(dc, 115, 175, 115, 170);
            break;
        case GRAPHIC_CAPACITOR:
            draw_battery(dc, 120, centerY, L"Quelle");
            draw_line(dc, 120, 100, 120, 82);
            draw_resistor(dc, 120, 82, 350, L"Ladestrom 10 mA");
            draw_line(dc, 350, 82, 515, 82);
            draw_line(dc, 515, 82, 515, 122);
            draw_line(dc, 493, 122, 537, 122);
            draw_line(dc, 493, 135, 537, 135);
            draw_line(dc, 515, 135, 515, 175);
            draw_line(dc, 515, 175, 120, 175);
            draw_line(dc, 120, 175, 120, 170);
            TextOutW(dc, 480, 151, L"C = 20 uF", 9);
            break;
        case GRAPHIC_RC:
            draw_battery(dc, 125, centerY, L"DC-Quelle");
            draw_line(dc, 125, 100, 125, 82);
            draw_resistor(dc, 125, 82, 370, L"Widerstand");
            draw_line(dc, 370, 82, 545, 82);
            draw_line(dc, 545, 82, 545, 120);
            draw_line(dc, 525, 120, 565, 120);
            draw_line(dc, 525, 134, 565, 134);
            draw_line(dc, 545, 134, 545, 175);
            draw_line(dc, 545, 175, 125, 175);
            draw_line(dc, 125, 175, 125, 170);
            TextOutW(dc, 514, 145, L"C", 1);
            break;
        case GRAPHIC_LED:
            draw_battery(dc, 110, centerY, L"5 V");
            draw_line(dc, 110, 100, 110, 82);
            draw_resistor(dc, 110, 82, 340, L"300 Ohm");
            draw_line(dc, 340, 82, 445, 82);
            draw_line(dc, 445, 62, 445, 102);
            {
                POINT triangle[3] = { { 445, 62 }, { 480, 82 }, { 445, 102 } };
                Polygon(dc, triangle, 3);
            }
            draw_line(dc, 482, 62, 482, 102);
            draw_line(dc, 482, 82, 610, 82);
            draw_line(dc, 610, 82, 610, 175);
            draw_line(dc, 610, 175, 110, 175);
            draw_line(dc, 110, 175, 110, 170);
            TextOutW(dc, 450, 110, L"LED 2 V", 8);
            break;
        case GRAPHIC_RECTIFIER:
            Ellipse(dc, 90, 92, 170, 172);
            TextOutW(dc, 118, 116, L"AC", 2);
            draw_line(dc, 170, 132, 295, 132);
            {
                POINT triangle[3] = { { 295, 110 }, { 330, 132 }, { 295, 154 } };
                Polygon(dc, triangle, 3);
            }
            draw_line(dc, 332, 109, 332, 155);
            draw_line(dc, 332, 132, 480, 132);
            draw_resistor(dc, 480, 132, 620, L"Last");
            draw_line(dc, 620, 132, 700, 132);
            draw_line(dc, 700, 132, 700, 185);
            draw_line(dc, 700, 185, 90, 185);
            draw_line(dc, 90, 185, 90, 172);
            TextOutW(dc, 350, 100, L"Diode", 5);
            break;
        case GRAPHIC_DIVIDER:
            draw_battery(dc, 125, centerY, L"10 V");
            draw_line(dc, 125, 100, 125, 82);
            draw_resistor(dc, 125, 82, 430, L"R1 = 2 kOhm");
            draw_line(dc, 430, 82, 520, 82);
            draw_vertical_resistor(dc, 520, 82, 175, L"R2 = 3 kOhm");
            draw_line(dc, 520, 175, 125, 175);
            draw_line(dc, 125, 175, 125, 170);
            draw_line(dc, 540, 82, 630, 82);
            draw_line(dc, 630, 82, 630, 95);
            draw_line(dc, 617, 95, 643, 95);
            draw_line(dc, 617, 162, 643, 162);
            draw_line(dc, 630, 162, 630, 175);
            TextOutW(dc, 645, 116, L"Uout", 4);
            break;
        case GRAPHIC_NONE:
            break;
    }

    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(panelBrush);
}

static BOOL normalized_answer_matches(const wchar_t *input,
                                      const wchar_t *candidate)
{
    wchar_t normalizedInput[128];
    wchar_t normalizedCandidate[128];
    size_t inputIndex = 0;
    size_t candidateIndex = 0;
    size_t outputIndex = 0;

    while (input[inputIndex] != L'\0' &&
           outputIndex < sizeof(normalizedInput) / sizeof(normalizedInput[0]) - 1) {
        wchar_t character = input[inputIndex++];
        if (character == L' ' || character == L'\t' ||
            character == L'\r' || character == L'\n') {
            continue;
        }
        normalizedInput[outputIndex++] =
            character >= L'A' && character <= L'Z'
                ? (wchar_t)(character + (L'a' - L'A'))
                : character;
    }
    normalizedInput[outputIndex] = L'\0';

    outputIndex = 0;
    while (candidate[candidateIndex] != L'\0' &&
           outputIndex < sizeof(normalizedCandidate) /
                             sizeof(normalizedCandidate[0]) - 1) {
        wchar_t character = candidate[candidateIndex++];
        if (character == L' ' || character == L'\t' ||
            character == L'\r' || character == L'\n') {
            continue;
        }
        normalizedCandidate[outputIndex++] =
            character >= L'A' && character <= L'Z'
                ? (wchar_t)(character + (L'a' - L'A'))
                : character;
    }
    normalizedCandidate[outputIndex] = L'\0';

    return wcscmp(normalizedInput, normalizedCandidate) == 0;
}

static void validate_current_task(void)
{
    const Task *task = &tasks[currentTask];
    TaskState *state = &taskStates[currentTask];

    if (task->mode == ANSWER_TEXT) {
        wchar_t input[128];
        GetWindowTextW(answerEdit, input, (int)(sizeof(input) / sizeof(input[0])));
        wcsncpy(state->textAnswer, input,
                sizeof(state->textAnswer) / sizeof(state->textAnswer[0]) - 1);
        state->textAnswer[sizeof(state->textAnswer) /
                          sizeof(state->textAnswer[0]) - 1] = L'\0';
        state->correct = normalized_answer_matches(input, task->answer);
        for (int i = 0; !state->correct && i < 4 &&
                        task->acceptedAnswers[i] != NULL; ++i) {
            if (normalized_answer_matches(input, task->acceptedAnswers[i])) {
                state->correct = TRUE;
                break;
            }
        }
    } else {
        state->selectedChoice = -1;
        for (int i = 0; i < task->choiceCount; ++i) {
            if (SendMessageW(choiceControls[i], BM_GETCHECK, 0, 0) == BST_CHECKED) {
                state->selectedChoice = i;
                break;
            }
        }
        state->correct = state->selectedChoice == task->correctChoice;
    }

    state->validated = TRUE;
    set_feedback_for_state();
}

static LRESULT CALLBACK window_procedure(HWND window, UINT message,
                                         WPARAM wParam, LPARAM lParam)
{
    switch (message) {
        case WM_CREATE:
            mainWindow = window;
            controlFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
            create_controls();
            if (titleControl == NULL || questionControl == NULL ||
                feedbackControl == NULL || answerEdit == NULL ||
                previousButton == NULL || nextButton == NULL ||
                validateButton == NULL || closeButton == NULL) {
                return -1;
            }
            for (int i = 0; i < 4; ++i) {
                if (choiceControls[i] == NULL) {
                    return -1;
                }
            }
            load_current_task();
            return 0;

        case WM_SIZE:
            update_layout();
            return 0;

        case WM_GETMINMAXINFO:
            ((MINMAXINFO *)lParam)->ptMinTrackSize.x = 760;
            ((MINMAXINFO *)lParam)->ptMinTrackSize.y = 560;
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case CONTROL_PREVIOUS:
                    if (currentTask > currentTopic * TASKS_PER_TOPIC) {
                        --currentTask;
                        load_current_task();
                    }
                    return 0;
                case CONTROL_NEXT:
                    if (currentTask < (currentTopic + 1) * TASKS_PER_TOPIC - 1) {
                        ++currentTask;
                        load_current_task();
                    }
                    return 0;
                case CONTROL_VALIDATE:
                    validate_current_task();
                    return 0;
                case CONTROL_CLOSE:
                    DestroyWindow(window);
                    return 0;
                case CONTROL_ANSWER_EDIT:
                    if (HIWORD(wParam) == EN_CHANGE && !loadingTask) {
                        GetWindowTextW(answerEdit,
                                       taskStates[currentTask].textAnswer,
                                       (int)(sizeof(taskStates[currentTask].textAnswer) /
                                             sizeof(taskStates[currentTask].textAnswer[0])));
                        taskStates[currentTask].validated = FALSE;
                        SetWindowTextW(feedbackControl, L"");
                    }
                    return 0;
                default:
                    if (LOWORD(wParam) >= CONTROL_CHOICE_0 &&
                        LOWORD(wParam) <= CONTROL_CHOICE_3 &&
                        HIWORD(wParam) == BN_CLICKED) {
                        taskStates[currentTask].selectedChoice =
                            LOWORD(wParam) - CONTROL_CHOICE_0;
                        taskStates[currentTask].validated = FALSE;
                        SetWindowTextW(feedbackControl, L"");
                        return 0;
                    }
                    break;
            }
            break;

        case WM_PAINT: {
            PAINTSTRUCT paint;
            RECT client;
            RECT graphicArea;
            HDC dc = BeginPaint(window, &paint);
            GetClientRect(window, &client);
            graphicArea.left = 24;
            graphicArea.top = 53;
            graphicArea.right = client.right - 24;
            graphicArea.bottom = 245;
            FillRect(dc, &graphicArea, (HBRUSH)(COLOR_WINDOW + 1));
            if (tasks[currentTask].graphic != GRAPHIC_NONE) {
                draw_graphic(dc, &tasks[currentTask],
                             client.right - client.left);
            }
            EndPaint(window, &paint);
            return 0;
        }

        case WM_DESTROY:
            mainWindow = NULL;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

int show_task_gui(int topic)
{
    static const wchar_t className[] = L"ElectronicsPracticeWindow";
    WNDCLASSW windowClass;
    HWND window;
    MSG message;
    int result;

    if (topic < 0 || topic >= (int)(sizeof(topicNames) / sizeof(topicNames[0]))) {
        return 0;
    }

    currentTopic = topic;
    currentTask = topic * TASKS_PER_TOPIC;
    memset(taskStates, 0, sizeof(taskStates));
    for (int i = 0; i < TASK_COUNT; ++i) {
        taskStates[i].selectedChoice = -1;
    }

    memset(&windowClass, 0, sizeof(windowClass));
    windowClass.lpfnWndProc = window_procedure;
    windowClass.hInstance = GetModuleHandleW(NULL);
    windowClass.hCursor = LoadCursorW(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    windowClass.lpszClassName = className;

    if (RegisterClassW(&windowClass) == 0) {
        MessageBoxW(NULL, L"Das Aufgabenfenster konnte nicht gestartet werden.",
                    L"Fehler", MB_OK | MB_ICONERROR);
        return 0;
    }

    window = CreateWindowExW(
        0, className, L"Elektronik-Aufgaben",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 940, 690,
        NULL, NULL, windowClass.hInstance, NULL);
    if (window == NULL) {
        UnregisterClassW(className, windowClass.hInstance);
        MessageBoxW(NULL, L"Das Aufgabenfenster konnte nicht erstellt werden.",
                    L"Fehler", MB_OK | MB_ICONERROR);
        return 0;
    }

    ShowWindow(window, SW_SHOWNORMAL);
    SetWindowPos(window, HWND_TOP, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    if (!SetForegroundWindow(window)) {
        FLASHWINFO flashInfo;
        flashInfo.cbSize = sizeof(flashInfo);
        flashInfo.hwnd = window;
        flashInfo.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
        flashInfo.uCount = 3;
        flashInfo.dwTimeout = 0;
        FlashWindowEx(&flashInfo);
    }
    UpdateWindow(window);
    while ((result = (int)GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    UnregisterClassW(className, windowClass.hInstance);
    return result >= 0;
}

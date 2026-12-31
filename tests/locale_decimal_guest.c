#define _CRT_SECURE_NO_WARNINGS
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int check_locale(const char *name, int comma)
{
    double d = 0.0;
    char *end = NULL;
    wchar_t *wend = NULL;
    char tail[16] = "";
    char buf[64] = "";
    const char *good_3_75 = comma ? "3,75" : "3.75";
    const wchar_t *wgood_3_75 = comma ? L"3,75" : L"3.75";
    const char *bad_3_75 = comma ? "3.75" : "3,75";
    const char *bad_tail = comma ? ".75" : ",75";
    const char *good_12_5x = comma ? "12,5x" : "12.5x";
    const wchar_t *wgood_12_5x = comma ? L"12,5x" : L"12.5x";
    const char *bad_12_5 = comma ? "12.5" : "12,5";
    const char *bad_5 = comma ? ".5" : ",5";
    const char *good_2_5 = comma ? "2,5" : "2.5";
    const char *good_1_25 = comma ? "1,25" : "1.25";

    if (!setlocale(LC_ALL, name)) return 1;
    if (sscanf(good_3_75, "%lf", &d) != 1 || d != 3.75) return 2;
    d = 0.0;
    if (swscanf(wgood_3_75, L"%lf", &d) != 1 || d != 3.75) return 3;
    d = 0.0;
    if (sscanf(bad_3_75, "%lf%15s", &d, tail) != 2 || d != 3.0 || strcmp(tail, bad_tail) != 0) return 4;
    if (strtod(good_12_5x, &end) != 12.5 || !end || *end != 'x') return 5;
    if (strtod(bad_12_5, &end) != 12.0 || !end || strcmp(end, bad_5) != 0) return 6;
    if (wcstod(wgood_12_5x, &wend) != 12.5 || !wend || *wend != L'x') return 7;
    if (atof(good_2_5) != 2.5) return 8;
    if (strtof(good_1_25, &end) != 1.25f || !end || *end != '\0') return 9;
    if (_gcvt_s(buf, sizeof(buf), 3.75, 4) != 0 || strcmp(buf, good_3_75) != 0) return 10;
    return 0;
}

int main(void)
{
    int rc;
    if ((rc = check_locale("C", 0)) != 0) return 10 + rc;
    if ((rc = check_locale("de-DE", 1)) != 0) return 20 + rc;
    if ((rc = check_locale("en-US", 0)) != 0) return 30 + rc;
    if ((rc = check_locale("de-DE", 1)) != 0) return 40 + rc;
    if ((rc = check_locale("C", 0)) != 0) return 50 + rc;
    return 0;
}

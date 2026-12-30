#ifndef BALATRO_LOC_H
#define BALATRO_LOC_H
#include <stdbool.h>
enum { LANGUAGE_ENGLISH = 1, LANGUAGE_COUNT = 15 };
void localization_load(int);
const char *loc_text(const char *);
const char *loc_item(const char *,int,const char *);
const char *language_code(int);
const char *language_name(int);
bool language_cjk(void);
#define L(s) loc_text(s)
#endif

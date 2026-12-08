#include "plan.h"

#include <ctype.h>

static int skip_space(FILE *input) {
    int ch;
    do {
        ch = fgetc(input);
    } while (ch != EOF && isspace(ch));
    return ch;
}

bool keyword(FILE *input, const char *expected) {
    int ch = skip_space(input);
    while (*expected && ch == (unsigned char)*expected) {
        ++expected;
        ch = fgetc(input);
    }
    return !*expected && (ch == EOF ? !ferror(input) : isspace(ch));
}

bool integer(FILE *input, int lower, int upper, int *result) {
    int ch = skip_space(input);
    bool negative = ch == '-';
    if (negative || ch == '+') {
        ch = fgetc(input);
    }
    if (ch < '0' || ch > '9') {
        return false;
    }
    int64_t magnitude = 0;
    int64_t limit = negative ? -(int64_t)lower : upper;
    do {
        magnitude = 10 * magnitude + ch - '0';
        if (magnitude > limit) {
            return false;
        }
        ch = fgetc(input);
    } while (ch >= '0' && ch <= '9');
    int64_t signed_value = negative ? -magnitude : magnitude;
    if ((ch == EOF ? ferror(input) : !isspace(ch)) || signed_value < lower || signed_value > upper) {
        return false;
    }
    *result = (int)signed_value;
    return true;
}

bool end_of_input(FILE *input) {
    return skip_space(input) == EOF && !ferror(input);
}

bool token(FILE *input, char *buffer, unsigned length) {
    int ch = skip_space(input);
    unsigned size = 0;
    while (ch != EOF && !isspace(ch)) {
        if (ch < 'a' || ch > 'z' || size + 1 >= length) return false;
        buffer[size++] = (char)ch;
        ch = fgetc(input);
    }
    buffer[size] = '\0';
    return size && !ferror(input);
}

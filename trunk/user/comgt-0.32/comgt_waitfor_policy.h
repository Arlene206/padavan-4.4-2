#ifndef COMGT_WAITFOR_POLICY_H
#define COMGT_WAITFOR_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

#define COMGT_WAITFOR_MAX_PATTERNS 20
#define COMGT_WAITFOR_PATTERN_SIZE 80
#define COMGT_WAITFOR_WINDOW_SIZE 127

struct comgt_waitfor_state {
    unsigned char patterns[COMGT_WAITFOR_MAX_PATTERNS]
                          [COMGT_WAITFOR_PATTERN_SIZE];
    size_t pattern_lengths[COMGT_WAITFOR_MAX_PATTERNS];
    size_t pattern_count;
    unsigned char window[COMGT_WAITFOR_WINDOW_SIZE];
    size_t window_length;
    int ignore_case;
};

static void
comgt_waitfor_init(struct comgt_waitfor_state *state, int ignore_case)
{
    if (state == NULL)
        return;
    memset(state, 0, sizeof(*state));
    state->ignore_case = (ignore_case != 0);
}

/* Store a bounded non-empty pattern; the twentieth slot is fully usable. */
static int
comgt_waitfor_add_pattern(struct comgt_waitfor_state *state,
                          const char *pattern)
{
    size_t length;
    size_t i;
    unsigned char ch;

    if (state == NULL || pattern == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (state->pattern_count >= COMGT_WAITFOR_MAX_PATTERNS) {
        errno = E2BIG;
        return -1;
    }

    length = strlen(pattern);
    if (length == 0) {
        errno = EINVAL;
        return -1;
    }
    if (length >= COMGT_WAITFOR_PATTERN_SIZE) {
        errno = EOVERFLOW;
        return -1;
    }

    for (i = 0; i < length; ++i) {
        ch = (unsigned char)pattern[i];
        if (state->ignore_case && ch >= 'A' && ch <= 'Z')
            ch = (unsigned char)(ch - 'A' + 'a');
        state->patterns[state->pattern_count][i] = ch;
    }
    state->patterns[state->pattern_count][length] = '\0';
    state->pattern_lengths[state->pattern_count] = length;
    ++state->pattern_count;
    return 0;
}

/*
 * Append one serial byte to the bounded rolling window and return the first
 * matching zero-based pattern index, -1 for no match, or -2 for bad state.
 */
static int
comgt_waitfor_feed_byte(struct comgt_waitfor_state *state,
                        unsigned char value)
{
    size_t i;
    size_t length;

    if (state == NULL ||
        state->pattern_count > COMGT_WAITFOR_MAX_PATTERNS ||
        state->window_length > COMGT_WAITFOR_WINDOW_SIZE) {
        errno = EINVAL;
        return -2;
    }

    if (state->ignore_case && value >= 'A' && value <= 'Z')
        value = (unsigned char)(value - 'A' + 'a');

    if (state->window_length < COMGT_WAITFOR_WINDOW_SIZE) {
        state->window[state->window_length++] = value;
    }
    else {
        memmove(state->window, state->window + 1,
                COMGT_WAITFOR_WINDOW_SIZE - 1);
        state->window[COMGT_WAITFOR_WINDOW_SIZE - 1] = value;
    }

    for (i = 0; i < state->pattern_count; ++i) {
        length = state->pattern_lengths[i];
        if (length > state->window_length)
            continue;
        if (memcmp(state->window + state->window_length - length,
                   state->patterns[i], length) == 0)
            return (int)i;
    }
    return -1;
}

#endif /* COMGT_WAITFOR_POLICY_H */

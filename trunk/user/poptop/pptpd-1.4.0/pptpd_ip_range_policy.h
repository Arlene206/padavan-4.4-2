#ifndef PPTPD_IP_RANGE_POLICY_H
#define PPTPD_IP_RANGE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

struct pptpd_ipv4_range {
        char prefix[13];
        char suffix[13];
        int lower;
        int upper;
};

static inline int
pptpd_ipv4_component_value(const char *text, int *value)
{
        size_t length, i;
        unsigned int parsed = 0;

        if (!text || !value) {
                errno = EINVAL;
                return -1;
        }
        length = strlen(text);
        if (length == 0 || length > 3) {
                errno = EINVAL;
                return -1;
        }
        for (i = 0; i < length; ++i) {
                if (text[i] < '0' || text[i] > '9') {
                        errno = EINVAL;
                        return -1;
                }
                parsed = parsed * 10U + (unsigned int)(text[i] - '0');
                if (parsed > 255U) {
                        errno = ERANGE;
                        return -1;
                }
        }
        *value = (int)parsed;
        return 0;
}

/* Identify only dotted, numeric strings containing exactly one range dash. */
static inline int
pptpd_is_ipv4_range_candidate(const char *text)
{
        int dots = 0;
        int dashes = 0;

        if (!text || !*text)
                return 0;
        while (*text) {
                if (*text == '.')
                        ++dots;
                else if (*text == '-')
                        ++dashes;
                else if (*text < '0' || *text > '9')
                        return 0;
                ++text;
        }
        return dots == 3 && dashes == 1;
}

static inline int
pptpd_ipv4_range_append(char *destination, size_t capacity, size_t *used,
                        const char *component, int separator)
{
        size_t length;

        if (!destination || !used || !component || capacity == 0 ||
            *used >= capacity) {
                errno = EINVAL;
                return -1;
        }
        length = strlen(component);
        if (separator) {
                if (*used >= capacity - 1) {
                        errno = EOVERFLOW;
                        return -1;
                }
                destination[(*used)++] = '.';
        }
        if (length >= capacity - *used) {
                errno = EOVERFLOW;
                return -1;
        }
        memcpy(destination + *used, component, length);
        *used += length;
        destination[*used] = '\0';
        return 0;
}

/*
 * Parse the legacy pptpd range notation. The varying octet may be in any
 * of the four positions, but all four octets and both bounds must be valid.
 */
static inline int
pptpd_parse_ipv4_range(const char *text, struct pptpd_ipv4_range *range)
{
        char octets[4][4] = {{0}};
        char current[4] = {0};
        char lower_text[4] = {0};
        char upper_text[4] = {0};
        const char *cursor;
        size_t current_length = 0;
        size_t used;
        int field = 0;
        int range_field = -1;
        int lower, upper, ignored, i;

        if (!text || !range || !pptpd_is_ipv4_range_candidate(text)) {
                errno = EINVAL;
                return -1;
        }

        for (cursor = text; *cursor; ++cursor) {
                if (*cursor >= '0' && *cursor <= '9') {
                        if (current_length >= sizeof(current) - 1) {
                                errno = EINVAL;
                                return -1;
                        }
                        current[current_length++] = *cursor;
                        continue;
                }
                if (*cursor == '-') {
                        if (range_field >= 0 || current_length == 0) {
                                errno = EINVAL;
                                return -1;
                        }
                        current[current_length] = '\0';
                        memcpy(lower_text, current, current_length + 1);
                        range_field = field;
                        current_length = 0;
                        current[0] = '\0';
                        continue;
                }
                if (*cursor == '.') {
                        if (current_length == 0 || field >= 3) {
                                errno = EINVAL;
                                return -1;
                        }
                        current[current_length] = '\0';
                        if (field == range_field)
                                memcpy(upper_text, current, current_length + 1);
                        else
                                memcpy(octets[field], current, current_length + 1);
                        ++field;
                        current_length = 0;
                        current[0] = '\0';
                        continue;
                }
                errno = EINVAL;
                return -1;
        }

        if (field != 3 || current_length == 0 || range_field < 0) {
                errno = EINVAL;
                return -1;
        }
        current[current_length] = '\0';
        if (field == range_field)
                memcpy(upper_text, current, current_length + 1);
        else
                memcpy(octets[field], current, current_length + 1);

        if (pptpd_ipv4_component_value(lower_text, &lower) != 0 ||
            pptpd_ipv4_component_value(upper_text, &upper) != 0)
                return -1;
        if (upper < lower) {
                errno = EINVAL;
                return -1;
        }
        for (i = 0; i < 4; ++i) {
                if (i != range_field &&
                    pptpd_ipv4_component_value(octets[i], &ignored) != 0)
                        return -1;
        }

        range->prefix[0] = '\0';
        used = 0;
        for (i = 0; i < range_field; ++i) {
                if (pptpd_ipv4_range_append(range->prefix,
                                            sizeof(range->prefix), &used,
                                            octets[i], i != 0) != 0)
                        return -1;
        }
        if (range_field > 0) {
                if (used >= sizeof(range->prefix) - 1) {
                        errno = EOVERFLOW;
                        return -1;
                }
                range->prefix[used++] = '.';
                range->prefix[used] = '\0';
        }

        range->suffix[0] = '\0';
        used = 0;
        if (range_field < 3) {
                if (pptpd_ipv4_range_append(range->suffix,
                                            sizeof(range->suffix), &used,
                                            ".", 0) != 0)
                        return -1;
        }
        for (i = range_field + 1; i < 4; ++i) {
                if (pptpd_ipv4_range_append(range->suffix,
                                            sizeof(range->suffix), &used,
                                            octets[i], i != range_field + 1) != 0)
                        return -1;
        }
        range->lower = lower;
        range->upper = upper;
        return 0;
}

#endif /* PPTPD_IP_RANGE_POLICY_H */

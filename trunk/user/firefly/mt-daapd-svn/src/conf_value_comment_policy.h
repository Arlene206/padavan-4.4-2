/*
 * The legacy mt-daapd parser treats '#' as the beginning of a comment.
 * Generated runas/admin_pw values can contain literal hashes, so allow a
 * backslash-escaped hash only for those credential keys.
 */
#ifndef MT_DAAPD_CONF_VALUE_COMMENT_POLICY_H
#define MT_DAAPD_CONF_VALUE_COMMENT_POLICY_H

#include <ctype.h>
#include <stddef.h>
#include <string.h>

static int
conf_value_key_equals(const char *key, size_t key_length,
                      const char *expected)
{
    size_t index;

    if (!key || !expected || strlen(expected) != key_length)
        return 0;
    for (index = 0; index < key_length; ++index) {
        if (tolower((unsigned char)key[index]) !=
            (unsigned char)expected[index])
            return 0;
    }
    return 1;
}

static int
conf_value_key_is_credential(const char *key)
{
    if (!key)
        return 0;
    return conf_value_key_equals(key, strlen(key), "runas") ||
           conf_value_key_equals(key, strlen(key), "admin_pw");
}

/* Match the key token before '=', space or tab, including compat-mode INI. */
static int
conf_value_line_uses_credential_escapes(const char *line)
{
    const char *key_start;
    const char *key_end;

    if (!line)
        return 0;

    key_start = line;
    while (*key_start == ' ' || *key_start == '\t')
        ++key_start;
    key_end = key_start;
    while (*key_end && *key_end != '=' && *key_end != ' ' &&
           *key_end != '\t' && *key_end != '\r' && *key_end != '\n')
        ++key_end;

    return conf_value_key_equals(key_start,
                                 (size_t)(key_end - key_start), "runas") ||
           conf_value_key_equals(key_start,
                                 (size_t)(key_end - key_start), "admin_pw");
}

/* First '#' not preceded by an odd backslash run remains the comment marker. */
static char *
conf_value_find_comment(char *line)
{
    char *cursor;
    int allow_escaped_hash;

    if (!line)
        return NULL;

    allow_escaped_hash = conf_value_line_uses_credential_escapes(line);
    for (cursor = line; *cursor; ++cursor) {
        char *previous;
        unsigned int backslashes = 0;

        if (*cursor != '#')
            continue;
        if (!allow_escaped_hash)
            return cursor;

        previous = cursor;
        while (previous > line && previous[-1] == '\\') {
            --previous;
            ++backslashes;
        }
        if ((backslashes & 1U) == 0U)
            return cursor;
    }
    return NULL;
}

/*
 * Writer doubles every backslash and escapes every hash when a credential
 * contains a hash. Decode only when the escaped-hash marker is present;
 * legacy values without that marker retain their historical backslashes.
 */
static void
conf_value_unescape_escaped_hashes(char *value)
{
    char *cursor;
    char *output;
    int has_escaped_hash = 0;

    if (!value)
        return;

    for (cursor = value; *cursor; ++cursor) {
        if (cursor[0] == '\\' && cursor[1] == '#') {
            has_escaped_hash = 1;
            break;
        }
    }
    if (!has_escaped_hash)
        return;

    cursor = value;
    output = value;
    while (*cursor) {
        if (cursor[0] == '\\' && cursor[1] == '\\') {
            *output++ = '\\';
            cursor += 2;
        } else if (cursor[0] == '\\' && cursor[1] == '#') {
            *output++ = '#';
            cursor += 2;
        } else {
            *output++ = *cursor++;
        }
    }
    *output = '\0';
}

#endif /* MT_DAAPD_CONF_VALUE_COMMENT_POLICY_H */

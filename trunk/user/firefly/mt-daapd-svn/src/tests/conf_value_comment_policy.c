#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../conf_value_comment_policy.h"

static char *
value_after_equals(char *line)
{
    char *value = strchr(line, '=');

    assert(value != NULL);
    ++value;
    while (*value == ' ' || *value == '\t')
        ++value;
    return value;
}

static void
trim_horizontal_tail(char *value)
{
    size_t length = strlen(value);

    while (length > 0 &&
           (value[length - 1] == ' ' || value[length - 1] == '\t')) {
        value[--length] = '\0';
    }
}

int
main(void)
{
    char with_hash_comment[] = "admin_pw = media\\#pass # trailing comment";
    char encoded_backslash_hash[128] = "admin_pw = media";
    char even_backslash_comment[128] = "admin_pw = value";
    char noncredential_comment[] = "custom_setting = before\\# legacy comment";
    char legacy_backslashes[] = "admin_pw = C:\\\\router";
    char uppercase_key[] = "ADMIN_PW = safe\\#value # comment";
    char compat_key[] = "runas media\\#user # trailing comment";
    char leading_comment[] = "# full-line comment";
    char *comment;
    char *value;
    char expected[128];

    comment = conf_value_find_comment(with_hash_comment);
    assert(comment != NULL && strcmp(comment, "# trailing comment") == 0);
    *comment = '\0';
    value = value_after_equals(with_hash_comment);
    trim_horizontal_tail(value);
    assert(conf_value_key_is_credential("admin_pw"));
    conf_value_unescape_escaped_hashes(value);
    assert(strcmp(value, "media#pass") == 0);

    /* Three backslashes before '#' represent one literal slash plus a hash. */
    strcat(encoded_backslash_hash, "\\\\");
    strcat(encoded_backslash_hash, "\\#");
    strcat(encoded_backslash_hash, "pass # trailing comment");
    comment = conf_value_find_comment(encoded_backslash_hash);
    assert(comment != NULL && strcmp(comment, "# trailing comment") == 0);
    *comment = '\0';
    value = value_after_equals(encoded_backslash_hash);
    trim_horizontal_tail(value);
    conf_value_unescape_escaped_hashes(value);
    assert(strcmp(value, "media\\#pass") == 0);

    /* An even slash run still starts a comment for credential keys. */
    strcat(even_backslash_comment, "\\\\");
    strcat(even_backslash_comment, "# trailing comment");
    comment = conf_value_find_comment(even_backslash_comment);
    assert(comment != NULL && strcmp(comment, "# trailing comment") == 0);
    *comment = '\0';
    value = value_after_equals(even_backslash_comment);
    conf_value_unescape_escaped_hashes(value);
    strcpy(expected, "value");
    strcat(expected, "\\\\");
    assert(strcmp(value, expected) == 0);

    /* Other INI keys retain the legacy rule: every '#' starts a comment. */
    comment = conf_value_find_comment(noncredential_comment);
    assert(comment != NULL && *comment == '#');

    /* Legacy backslashes without an escaped hash are never decoded. */
    value = value_after_equals(legacy_backslashes);
    conf_value_unescape_escaped_hashes(value);
    assert(strcmp(value, "C:\\\\router") == 0);

    /* Compat-mode key/value lines use whitespace rather than '='. */
    comment = conf_value_find_comment(compat_key);
    assert(comment != NULL && strcmp(comment, "# trailing comment") == 0);
    assert(conf_value_line_uses_credential_escapes(compat_key));

    comment = conf_value_find_comment(uppercase_key);
    assert(comment != NULL && strcmp(comment, "# comment") == 0);
    assert(conf_value_line_uses_credential_escapes(uppercase_key));
    assert(conf_value_find_comment(leading_comment) == leading_comment);
    assert(conf_value_find_comment(NULL) == NULL);
    conf_value_unescape_escaped_hashes(NULL);

    puts("Firefly INI credential escaped-hash comment policy: PASS");
    return 0;
}

#ifndef NVRAM_CLI_POLICY_H
#define NVRAM_CLI_POLICY_H

#include <stddef.h>
#include <errno.h>
#include <string.h>

/* The largest current service startup transaction captures thirteen keys. */
#define NVRAM_CLI_SNAPSHOT_MAX_FIELDS 16U

static inline int
nvram_cli_snapshot_count_valid(size_t count)
{
    return count > 0 && count <= NVRAM_CLI_SNAPSHOT_MAX_FIELDS;
}

/*
 * NVRAM profile and show buffers can contain Wi-Fi, VPN and administrator
 * credentials. Volatile stores prevent the compiler from removing the wipe.
 */
static void
nvram_cli_secure_clear(void *buffer, size_t length)
{
    volatile unsigned char *cursor = (volatile unsigned char *)buffer;

    if (!buffer)
        return;
    while (length > 0) {
        *cursor++ = 0;
        --length;
    }
}

/* Copy and split a command-line name=value pair without truncation. */
static int
nvram_cli_parse_assignment(char *storage, size_t storage_size,
                            const char *argument,
                            size_t max_name_length,
                            size_t max_value_length,
                            char **name, char **value)
{
    size_t argument_length;
    size_t name_length;
    size_t value_length;
    const char *separator;

    if (name)
        *name = NULL;
    if (value)
        *value = NULL;

    if (!storage || storage_size == 0 || !argument || !name || !value)
        return -1;

    argument_length = strlen(argument);
    if (argument_length == 0 || argument_length >= storage_size)
        return -1;

    separator = (const char *)memchr(argument, '=', argument_length);
    if (!separator || separator == argument)
        return -1;

    name_length = (size_t)(separator - argument);
    value_length = argument_length - name_length - 1;
    if (name_length > max_name_length || value_length > max_value_length)
        return -1;

    memcpy(storage, argument, argument_length + 1);
    storage[name_length] = '\0';
    *name = storage;
    *value = storage + name_length + 1;
    return 0;
}

/* Map checked-get results without confusing backend errors with absence. */
static int
nvram_cli_get_error_status(int api_status, int saved_errno)
{
    if (api_status == 0 || api_status == 1)
        return 0;
    if (api_status < 0 && saved_errno > 0)
        return saved_errno;
    return EIO;
}

/*
 * Table defaults describe a key itself or the base of a decimal-indexed
 * table. Match only that complete grammar; substring matches can whitelist
 * unrelated profile names that merely contain a privileged table key.
 */
static int
nvram_cli_table_key_matches(const char *name, const char *prefix)
{
    const unsigned char *suffix;
    size_t prefix_length;

    if (!name || !prefix || !*prefix)
        return 0;

    prefix_length = strlen(prefix);
    if (strncmp(name, prefix, prefix_length) != 0)
        return 0;

    suffix = (const unsigned char *)(name + prefix_length);
    if (*suffix == '\0')
        return 1;
    if (*suffix < '0' || *suffix > '9')
        return 0;

    do {
        ++suffix;
    } while (*suffix >= '0' && *suffix <= '9');

    return *suffix == '\0';
}


/*
 * Copy a set of NVRAM values while one caller-owned transaction is held.
 * A missing key is a successful empty value; a backend error is not.
 */
struct nvram_cli_snapshot_ops {
    int (*begin)(void *context);
    int (*get)(void *context, const char *name, const char **value);
    int (*end)(void *context);
};

static int
nvram_cli_snapshot_read(const char *const names[],
                        char *const destinations[],
                        const size_t destination_sizes[],
                        size_t count,
                        const struct nvram_cli_snapshot_ops *ops,
                        void *context)
{
    size_t i;
    size_t value_length;
    const char *value;
    int begun;
    int status;
    int saved_errno;
    int end_errno;

    if (!destinations || !destination_sizes || count == 0) {
        errno = EINVAL;
        return -1;
    }

    for (i = 0; i < count; ++i) {
        if (destinations[i] && destination_sizes[i] > 0)
            nvram_cli_secure_clear(destinations[i], destination_sizes[i]);
    }

    if (!names || !ops || !ops->begin || !ops->get || !ops->end) {
        errno = EINVAL;
        return -1;
    }
    for (i = 0; i < count; ++i) {
        if (!names[i] || !names[i][0] ||
            !destinations[i] || destination_sizes[i] == 0) {
            errno = EINVAL;
            return -1;
        }
    }

    begun = 0;
    saved_errno = 0;
    errno = 0;
    status = ops->begin(context);
    if (status != 0) {
        saved_errno = errno > 0 ? errno : EIO;
        goto failed;
    }
    begun = 1;

    for (i = 0; i < count; ++i) {
        value = NULL;
        errno = 0;
        status = ops->get(context, names[i], &value);
        end_errno = errno;
        if (status == 0)
            continue;
        if (status != 1 || !value) {
            saved_errno = (status < 0 && end_errno > 0) ?
                          end_errno : EIO;
            goto finish;
        }

        value_length = strlen(value);
        if (value_length >= destination_sizes[i]) {
            saved_errno = ENOSPC;
            goto finish;
        }
        memcpy(destinations[i], value, value_length + 1);
    }

finish:
    errno = 0;
    status = ops->end(context);
    end_errno = errno;
    begun = 0;
    if (status != 0 && saved_errno == 0)
        saved_errno = end_errno > 0 ? end_errno : EIO;
    if (saved_errno != 0)
        goto failed;
    return 0;

failed:
    if (begun) {
        errno = 0;
        status = ops->end(context);
        end_errno = errno;
        if (saved_errno == 0)
            saved_errno = (status != 0 && end_errno > 0) ?
                          end_errno : EIO;
    }
    for (i = 0; i < count; ++i) {
        if (destinations[i] && destination_sizes[i] > 0)
            nvram_cli_secure_clear(destinations[i], destination_sizes[i]);
    }
    errno = saved_errno > 0 ? saved_errno : EIO;
    return -1;
}

/* Encode values as colon-separated Base64 fields; '-' means an empty key. */
static int
nvram_cli_snapshot_encode(const char *const values[],
                          size_t count,
                          char *destination,
                          size_t capacity)
{
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i;
    size_t input_length;
    size_t encoded_length;
    size_t required;
    size_t offset;
    size_t output_offset;
    size_t remaining;
    unsigned int triple;

    if (destination && capacity > 0)
        nvram_cli_secure_clear(destination, capacity);
    if (!values || count == 0 || !destination || capacity == 0) {
        errno = EINVAL;
        return -1;
    }

    required = 1;
    for (i = 0; i < count; ++i) {
        if (!values[i]) {
            errno = EINVAL;
            return -1;
        }
        input_length = strlen(values[i]);
        if (input_length == 0) {
            encoded_length = 1;
        } else {
            if (input_length > (size_t)-1 - 2) {
                errno = EOVERFLOW;
                return -1;
            }
            encoded_length = ((input_length + 2) / 3);
            if (encoded_length > (size_t)-1 / 4) {
                errno = EOVERFLOW;
                return -1;
            }
            encoded_length *= 4;
        }
        if (encoded_length > (size_t)-1 - required) {
            errno = EOVERFLOW;
            return -1;
        }
        required += encoded_length;
        if (i + 1 < count) {
            if (required == (size_t)-1) {
                errno = EOVERFLOW;
                return -1;
            }
            ++required;
        }
    }
    if (required > capacity) {
        errno = ENOSPC;
        return -1;
    }

    output_offset = 0;
    for (i = 0; i < count; ++i) {
        if (i > 0)
            destination[output_offset++] = ':';
        input_length = strlen(values[i]);
        if (input_length == 0) {
            destination[output_offset++] = '-';
            continue;
        }

        offset = 0;
        while (offset < input_length) {
            remaining = input_length - offset;
            triple = ((unsigned int)(unsigned char)values[i][offset]) << 16;
            if (remaining > 1)
                triple |= ((unsigned int)(unsigned char)values[i][offset + 1]) << 8;
            if (remaining > 2)
                triple |= (unsigned int)(unsigned char)values[i][offset + 2];

            destination[output_offset++] = alphabet[(triple >> 18) & 0x3f];
            destination[output_offset++] = alphabet[(triple >> 12) & 0x3f];
            destination[output_offset++] = remaining > 1 ?
                alphabet[(triple >> 6) & 0x3f] : '=';
            destination[output_offset++] = remaining > 2 ?
                alphabet[triple & 0x3f] : '=';
            offset += remaining > 2 ? 3 : remaining;
        }
    }
    destination[output_offset] = '\0';
    return 0;
}

#endif /* NVRAM_CLI_POLICY_H */

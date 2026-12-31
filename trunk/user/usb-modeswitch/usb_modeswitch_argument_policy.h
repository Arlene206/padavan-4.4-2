#ifndef USB_MODESWITCH_ARGUMENT_POLICY_H
#define USB_MODESWITCH_ARGUMENT_POLICY_H

#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#define USB_MODESWITCH_MBIM_SCAN_ERROR (-2)

/* Do not silently ignore config parameters beyond the fixed inventory. */
static int
usb_modeswitch_config_parameter_slot_available(size_t stored_count,
                                               size_t capacity)
{
    return stored_count < capacity;
}

/* ReadParseParam() caches one input stream; a second source is ambiguous. */
static int
usb_modeswitch_config_source_is_allowed(int sources_seen)
{
    return sources_seen == 0;
}

/* Copy a config string only when its complete value fits the destination. */
static int
usb_modeswitch_copy_config_string(char *destination, size_t destination_size,
                                  const char *source)
{
    size_t length;

    if (destination == NULL || destination_size == 0 || source == NULL)
        return -1;

    length = strlen(source);
    if (length >= destination_size)
        return -1;

    memcpy(destination, source, length + 1U);
    return 0;
}

/* Parse a complete integer token and leave *value unchanged on failure. */
static int
usb_modeswitch_parse_integer(const char *text, int base,
                             long minimum, long maximum, long *value)
{
    char *end;
    long parsed;

    if (text == NULL || value == NULL || minimum > maximum ||
        (base != 0 && (base < 2 || base > 36)))
        return -1;

    /* strtol skips leading whitespace; numeric tokens must be exact. */
    if (isspace((unsigned char)text[0]))
        return -1;

    errno = 0;
    parsed = strtol(text, &end, base);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed < minimum || parsed > maximum)
        return -1;

    *value = parsed;
    return 0;
}

/* Keep useconds below one million and avoid signed milliseconds * 1000. */
static int
usb_modeswitch_split_milliseconds(int milliseconds,
                                  unsigned int *seconds,
                                  unsigned int *microseconds)
{
    if (milliseconds < 0 || seconds == NULL || microseconds == NULL)
        return -1;

    *seconds = (unsigned int)(milliseconds / 1000);
    *microseconds = (unsigned int)(milliseconds % 1000) * 1000U;
    return 0;
}

static int
usb_modeswitch_mbim_scan_failed(int result)
{
    return result == USB_MODESWITCH_MBIM_SCAN_ERROR;
}

/*
 * A successful class match is trustworthy only when no earlier candidate
 * or configuration descriptor failed during the same device-list scan.
 */
static int
usb_modeswitch_mbim_match_allowed(int scan_error)
{
    return scan_error == 0;
}

/*
 * The MBIM query may run without a bus/device selector. In both search
 * modes it must identify the requested default VID/PID; only the bus/device
 * restriction is optional.
 */
static int
usb_modeswitch_mbim_device_matches(int restrict_bus_device,
                                   int device_bus, int device_address,
                                   int expected_bus, int expected_address,
                                   unsigned int device_vendor,
                                   unsigned int device_product,
                                   unsigned int expected_vendor,
                                   unsigned int expected_product)
{
    if (restrict_bus_device &&
        (device_bus != expected_bus || device_address != expected_address))
        return 0;

    return device_vendor == expected_vendor &&
           device_product == expected_product;
}

/* libusb returns a nonnegative device count and a non-NULL owned list. */
static int
usb_modeswitch_device_list_is_valid(ssize_t device_count, const void *devices)
{
    return device_count >= 0 && devices != NULL;
}

#define USB_MODESWITCH_DEVICE_SCAN_ERROR (-1)

static int
usb_modeswitch_device_scan_result_is_error(int num_found)
{
    return num_found == USB_MODESWITCH_DEVICE_SCAN_ERROR;
}

static int
usb_modeswitch_device_descriptor_query_failed(int descriptor_status)
{
    return descriptor_status < 0;
}

/* libusb's OTHER error value is -99; use it for malformed successful output. */
#define USB_MODESWITCH_SCAN_STRUCTURE_ERROR (-99)

static int
usb_modeswitch_scan_error_status(int operation_status)
{
    return operation_status < 0 ?
           operation_status : USB_MODESWITCH_SCAN_STRUCTURE_ERROR;
}

/*
 * Copy command-line protocol messages without allowing a full-capacity
 * argument to leave the fixed-size destination unterminated.
 *
 * A rejected value leaves the destination untouched.
 */
static int
usb_modeswitch_copy_message_argument(char *destination,
                                     size_t destination_size,
                                     const char *source)
{
    size_t length;

    if (destination == NULL || destination_size == 0 || source == NULL)
        return -1;

    length = strlen(source);
    if (length >= destination_size)
        return -1;

    memcpy(destination, source, length + 1);
    return 0;
}

/*
 * Copy one -f embedded configuration line into the fixed parser buffer.
 * Reject rather than truncate a line that cannot retain its NUL terminator.
 */
static int
usb_modeswitch_copy_config_line(char *destination, size_t destination_size,
                                const char *source)
{
    size_t length;

    if (destination == NULL || destination_size == 0 || source == NULL)
        return -1;
    length = strlen(source);
    if (length >= destination_size)
        return -1;
    memcpy(destination, source, length + 1);
    return 0;
}

/*
 * Read one complete configuration line. Return 1 for a line, 0 for EOF,
 * -1 for invalid input/I/O failure, -2 for an overlong line, and -3 for an
 * embedded NUL byte. Always consume the full physical line before returning
 * an input error so a suffix cannot be reinterpreted as another setting.
 *
 * Count bytes as they are read rather than using strlen(): fgets() can store
 * embedded NUL bytes, which would otherwise hide the remainder of the line.
 * Preserve newline bytes when they fit so the existing parser sees the same
 * line representation as it did with fgets().
 */
static int
usb_modeswitch_read_config_line(FILE *stream, char *destination,
                                size_t destination_size)
{
    size_t length = 0;
    int next;
    int following;
    int saw_input = 0;
    int overlong = 0;
    int embedded_nul = 0;

    if (stream == NULL || destination == NULL || destination_size < 2)
        return -1;

    destination[0] = '\0';
    for (;;) {
        next = fgetc(stream);
        if (next == EOF) {
            if (ferror(stream)) {
                destination[0] = '\0';
                return -1;
            }
            if (!saw_input)
                return 0;
            break;
        }

        saw_input = 1;
        if (next == '\n') {
            if (length < destination_size - 1)
                destination[length++] = '\n';
            break;
        }

        if (length == destination_size - 1) {
            /*
             * Match the old full-buffer probe: a trailing CRLF (or terminal
             * CR at EOF) is a line ending, not an extra payload byte.
             */
            if (next == '\r') {
                following = fgetc(stream);
                if (following == '\n')
                    break;
                if (following == EOF && !ferror(stream))
                    break;
                if (following == '\0')
                    embedded_nul = 1;
                overlong = 1;
                while (following != EOF && following != '\n')
                    following = fgetc(stream);
                if (ferror(stream)) {
                    destination[0] = '\0';
                    return -1;
                }
                break;
            }

            if (next == '\0')
                embedded_nul = 1;
            overlong = 1;
            do {
                next = fgetc(stream);
            } while (next != EOF && next != '\n');
            if (ferror(stream)) {
                destination[0] = '\0';
                return -1;
            }
            break;
        }

        if (next == '\0')
            embedded_nul = 1;
        else
            destination[length] = (char)next;
        length++;
    }

    if (overlong || embedded_nul) {
        destination[0] = '\0';
        return overlong ? -2 : -3;
    }

    destination[length] = '\0';
    return 1;
}


/*
 * Duplicate one validated string using the supplied allocator.
 * Keeping allocation injectable makes the production OOM branch testable.
 */
static char *
usb_modeswitch_duplicate_string(const char *source,
                                     void *(*allocate)(size_t))
{
    size_t length;
    char *copy;

    if (source == NULL || allocate == NULL)
        return NULL;

    length = strlen(source);
    copy = (char *)allocate(length + 1U);
    if (copy == NULL)
        return NULL;

    memcpy(copy, source, length + 1U);
    return copy;
}

/*
 * Check every level needed before reading the first interface's first
 * alternate-setting descriptor. A failed libusb query is never a match.
 */
static int
usb_modeswitch_interface_array_is_valid(int descriptor_status,
                                        size_t interface_count,
                                        const void *interfaces)
{
    return descriptor_status == 0 && interface_count != 0 &&
           interfaces != NULL;
}

static int
usb_modeswitch_altsetting_array_is_valid(int altsetting_count,
                                         const void *altsettings)
{
    /*
     * libusb reports num_altsetting as a signed int. Do not convert a
     * negative/corrupt count to size_t before validating it.
     */
    return altsetting_count > 0 && altsettings != NULL;
}

typedef int (*usb_modeswitch_altsetting_reader)(size_t interface_index,
                                                   int *altsetting_count,
                                                   const void **altsettings,
                                                   void *context);

/*
 * Require a complete descriptor set before callers perform interface-wide
 * operations. A partially readable interface list is not a safe inventory.
 */
static int
usb_modeswitch_all_interface_altsettings_are_valid(
    size_t interface_count, usb_modeswitch_altsetting_reader reader,
    void *context)
{
    size_t interface_index;
    int altsetting_count;
    const void *altsettings;

    if (interface_count == 0 || reader == NULL || context == NULL)
        return 0;

    for (interface_index = 0; interface_index < interface_count;
         interface_index++) {
        altsetting_count = 0;
        altsettings = NULL;
        if (reader(interface_index, &altsetting_count, &altsettings,
                   context) != 0 ||
            !usb_modeswitch_altsetting_array_is_valid(altsetting_count,
                                                       altsettings))
            return 0;
    }
    return 1;
}


static int
usb_modeswitch_endpoint_array_is_valid(int endpoint_count,
                                       const void *endpoints)
{
    return endpoint_count == 0 || (endpoint_count > 0 && endpoints != NULL);
}

static int
usb_modeswitch_first_interface_altsetting_is_valid(
    int descriptor_status, size_t interface_count, const void *interfaces,
    size_t altsetting_count, const void *altsettings)
{
    return usb_modeswitch_interface_array_is_valid(
               descriptor_status, interface_count, interfaces) &&
           usb_modeswitch_altsetting_array_is_valid(
               altsetting_count, altsettings);
}

/* USB vendor/product IDs are unsigned 16-bit descriptor fields. */
static int
usb_modeswitch_usb_id_is_valid(int value)
{
    return value >= 0 && value <= 0xffff;
}

/* bInterfaceClass is an unsigned 8-bit descriptor field. */
static int
usb_modeswitch_class_is_valid(int value)
{
    return value >= 0 && value <= 0xff;
}

/*
 * Format one USB product ID into a four-hex-digit string.
 * Validate the value and complete destination capacity before writing.
 */
static int
usb_modeswitch_format_usb_id(char *destination, size_t destination_size,
                             int value)
{
    int written;

    if (destination == NULL || destination_size < 5U ||
        !usb_modeswitch_usb_id_is_valid(value))
        return -1;

    written = snprintf(destination, destination_size, "%04x",
                       (unsigned int)value);
    if (written != 4) {
        destination[0] = '\0';
        return -1;
    }
    return 0;
}

#endif

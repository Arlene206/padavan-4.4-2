#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "usb_modeswitch_argument_policy.h"
#include "usb_modeswitch_driver_policy.h"
#include "usb_modeswitch_reset_policy.h"
#include "usb_modeswitch_transfer_policy.h"
#include "usb_modeswitch_success_policy.h"
#include "usb_modeswitch_message_alloc_policy.h"
#include "usb_modeswitch_signal_policy.h"
#include "usb_modeswitch_dispatcher_argument_policy.h"

#define MESSAGE_CAPACITY 1024

static int allocation_should_fail;
static size_t allocation_requested;

static void *
test_config_allocator(size_t size)
{
    allocation_requested = size;
    if (allocation_should_fail)
        return NULL;
    return malloc(size);
}

struct guarded_message {
    unsigned char before;
    char value[MESSAGE_CAPACITY];
    unsigned char after;
};

static int
fail(const char *message)
{
    fprintf(stderr, "USB modeswitch argument bounds regression: FAIL: %s\n",
            message);
    return 1;
}

static int
test_sigterm_handler_uses_async_safe_termination(void)
{
    pid_t child;
    int status;

    child = fork();
    if (child < 0)
        return fail("could not fork SIGTERM handler regression child");
    if (child == 0) {
        if (signal(SIGTERM, usb_modeswitch_termination_handler) == SIG_ERR)
            _exit(126);
        if (raise(SIGTERM) != 0)
            _exit(125);
        _exit(124);
    }

    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        return fail("could not wait for SIGTERM handler regression child");
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 128 + SIGTERM)
        return fail("SIGTERM handler did not terminate with the failure status 128 + signal");

    return 0;
}

static int
check_config_file_line(const char *input, size_t input_length,
                       int expected_status, size_t expected_length)
{
    FILE *stream;
    char buffer[MESSAGE_CAPACITY];
    int status;

    stream = tmpfile();
    if (stream == NULL)
        return fail("could not create temporary config stream");
    if (fwrite(input, 1, input_length, stream) != input_length) {
        fclose(stream);
        return fail("could not write temporary config stream");
    }
    rewind(stream);
    status = usb_modeswitch_read_config_line(stream, buffer, sizeof(buffer));
    if (status != expected_status) {
        fclose(stream);
        return fail("overlong file config line was accepted or line status was wrong");
    }
    if (status == 1 && strlen(buffer) != expected_length) {
        fclose(stream);
        return fail("maximum-size file config line was not preserved");
    }
    if (status < 0 && buffer[0] != '\0') {
        fclose(stream);
        return fail("rejected file config line left partial data in destination");
    }
    if (fclose(stream) != 0)
        return fail("could not close temporary config stream");
    return 0;
}


static int
check_embedded_nul_line_consumes_remainder(void)
{
    static const char input[] = {
        'k', '=', 'v', '\0', 'x', '=', 'y', '\n',
        'z', '=', '1', '\n'
    };
    FILE *stream;
    char buffer[MESSAGE_CAPACITY];
    int status;

    stream = tmpfile();
    if (stream == NULL)
        return fail("could not create embedded NUL config stream");
    if (fwrite(input, 1, sizeof(input), stream) != sizeof(input)) {
        fclose(stream);
        return fail("could not write embedded NUL config stream");
    }
    rewind(stream);

    status = usb_modeswitch_read_config_line(stream, buffer, sizeof(buffer));
    if (status != -3 || buffer[0] != '\0') {
        fclose(stream);
        return fail("embedded NUL config line was accepted");
    }
    status = usb_modeswitch_read_config_line(stream, buffer, sizeof(buffer));
    if (status != 1 || strcmp(buffer, "z=1\n") != 0) {
        fclose(stream);
        return fail("embedded NUL config line remainder was not consumed");
    }
    if (fclose(stream) != 0)
        return fail("could not close embedded NUL config stream");
    return 0;
}


static size_t message_allocation_calls;
static size_t message_allocation_fail_at;
static size_t message_release_calls;

static void *
test_message_calloc(size_t count, size_t size)
{
    message_allocation_calls++;
    if (message_allocation_calls == message_allocation_fail_at) {
        errno = ENOMEM;
        return NULL;
    }
    return calloc(count, size);
}

static void
test_message_free(void *pointer)
{
    message_release_calls++;
    free(pointer);
}

static int
test_message_buffer_allocation_is_atomic(void)
{
    char **messages = NULL;
    size_t i;

    message_allocation_calls = 0;
    message_allocation_fail_at = 0;
    message_release_calls = 0;
    if (usb_modeswitch_allocate_message_buffers(
            &messages, 3, 16, test_message_calloc, test_message_free) != 0)
        return fail("complete message-buffer allocation unexpectedly failed");
    if (messages == NULL || message_allocation_calls != 4)
        return fail("complete message-buffer allocation did not publish all slots");
    for (i = 0; i < 3; i++) {
        if (messages[i] == NULL || messages[i][0] != '\0')
            return fail("message buffers were not zero-initialized");
    }
    for (i = 0; i < 3; i++)
        test_message_free(messages[i]);
    test_message_free(messages);
    if (message_release_calls != 4)
        return fail("successful message buffers were not individually releasable");

    messages = (char **)1;
    message_allocation_calls = 0;
    message_allocation_fail_at = 1;
    message_release_calls = 0;
    if (usb_modeswitch_allocate_message_buffers(
            &messages, 3, 16, test_message_calloc, test_message_free) == 0 ||
        messages != NULL || errno != ENOMEM || message_release_calls != 0)
        return fail("message-vector allocation failure was not returned safely");

    messages = (char **)1;
    message_allocation_calls = 0;
    message_allocation_fail_at = 2;
    message_release_calls = 0;
    if (usb_modeswitch_allocate_message_buffers(
            &messages, 3, 16, test_message_calloc, test_message_free) == 0 ||
        messages != NULL || errno != ENOMEM || message_release_calls != 1)
        return fail("first message-buffer allocation failure leaked the vector");

    messages = (char **)1;
    message_allocation_calls = 0;
    message_allocation_fail_at = 3;
    message_release_calls = 0;
    if (usb_modeswitch_allocate_message_buffers(
            &messages, 3, 16, test_message_calloc, test_message_free) == 0 ||
        messages != NULL || errno != ENOMEM || message_release_calls != 2)
        return fail("later message-buffer allocation failure leaked partial state");

    messages = (char **)1;
    errno = 0;
    if (usb_modeswitch_allocate_message_buffers(
            &messages, (size_t)-1, 1, test_message_calloc, test_message_free) == 0 ||
        messages != NULL || errno != EOVERFLOW)
        return fail("message-vector size overflow was not rejected before allocation");

    errno = 0;
    if (usb_modeswitch_allocate_message_buffers(
            &messages, 0, 16, test_message_calloc, test_message_free) == 0 ||
        messages != NULL || errno != EINVAL)
        return fail("zero-sized message-vector request was not rejected");

    return 0;
}


static int
test_first_interface_altsetting_validation(void)
{
    int interfaces[1] = { 0 };
    int altsettings[1] = { 0 };

    if (!usb_modeswitch_first_interface_altsetting_is_valid(
            0, 1, interfaces, 1, altsettings))
        return fail("valid first interface alternate setting was rejected");
    if (usb_modeswitch_first_interface_altsetting_is_valid(
            -5, 1, interfaces, 1, altsettings))
        return fail("failed libusb configuration query was accepted");
    if (usb_modeswitch_first_interface_altsetting_is_valid(
            0, 0, NULL, 0, NULL))
        return fail("configuration without interfaces was accepted");
    if (usb_modeswitch_first_interface_altsetting_is_valid(
            0, 1, interfaces, 0, NULL))
        return fail("interface without alternate settings was accepted");
    if (usb_modeswitch_first_interface_altsetting_is_valid(
            0, 1, interfaces, 1, NULL))
        return fail("NULL alternate-setting array was accepted");
    if (!usb_modeswitch_interface_array_is_valid(0, 1, interfaces) ||
        usb_modeswitch_interface_array_is_valid(-5, 1, interfaces) ||
        usb_modeswitch_interface_array_is_valid(0, 0, NULL))
        return fail("MBIM interface-array status or bounds validation failed");
    if (!usb_modeswitch_altsetting_array_is_valid(1, altsettings) ||
        usb_modeswitch_altsetting_array_is_valid(0, altsettings) ||
        usb_modeswitch_altsetting_array_is_valid(-1, altsettings) ||
        usb_modeswitch_altsetting_array_is_valid(1, NULL))
        return fail("MBIM alternate-setting bounds validation failed");
    if (!usb_modeswitch_endpoint_array_is_valid(0, NULL) ||
        !usb_modeswitch_endpoint_array_is_valid(1, altsettings) ||
        usb_modeswitch_endpoint_array_is_valid(1, NULL) ||
        usb_modeswitch_endpoint_array_is_valid(-1, altsettings))
        return fail("active configuration endpoint-array bounds validation failed");

    return 0;
}


struct test_interface_altsetting {
    int count;
    const void *descriptors;
};

struct test_interface_config {
    size_t interface_count;
    struct test_interface_altsetting interfaces[3];
};

static int
read_test_interface_altsettings(size_t interface_index,
                                int *altsetting_count,
                                const void **altsettings,
                                void *context)
{
    struct test_interface_config *config =
        (struct test_interface_config *)context;

    if (config == NULL || altsetting_count == NULL || altsettings == NULL ||
        interface_index >= config->interface_count)
        return -1;

    *altsetting_count = config->interfaces[interface_index].count;
    *altsettings = config->interfaces[interface_index].descriptors;
    return 0;
}


static int
test_detach_driver_altsetting_preflight_policy(void)
{
    struct test_interface_config config;
    unsigned char descriptor;

    memset(&config, 0, sizeof(config));
    config.interface_count = 2;
    config.interfaces[0].count = 1;
    config.interfaces[0].descriptors = &descriptor;
    config.interfaces[1].count = 1;
    config.interfaces[1].descriptors = &descriptor;

    if (!usb_modeswitch_all_interface_altsettings_are_valid(
            config.interface_count, read_test_interface_altsettings,
            &config))
        return fail("complete interface descriptor set was rejected");

    config.interfaces[1].count = 0;
    if (usb_modeswitch_all_interface_altsettings_are_valid(
            config.interface_count, read_test_interface_altsettings,
            &config))
        return fail("a missing later interface descriptor was hidden by an earlier valid interface");

    config.interfaces[1].count = -1;
    if (usb_modeswitch_all_interface_altsettings_are_valid(
            config.interface_count, read_test_interface_altsettings,
            &config))
        return fail("a negative later alternate-setting count was accepted");

    config.interfaces[1].count = 1;
    config.interfaces[1].descriptors = NULL;
    if (usb_modeswitch_all_interface_altsettings_are_valid(
            config.interface_count, read_test_interface_altsettings,
            &config))
        return fail("a NULL later alternate-setting array was accepted");

    config.interfaces[1].descriptors = &descriptor;
    if (usb_modeswitch_all_interface_altsettings_are_valid(
            0, read_test_interface_altsettings, &config) ||
        usb_modeswitch_all_interface_altsettings_are_valid(
            config.interface_count, NULL, &config) ||
        usb_modeswitch_all_interface_altsettings_are_valid(
            config.interface_count, read_test_interface_altsettings, NULL))
        return fail("invalid whole-interface preflight arguments were accepted");

    return 0;
}


static int
test_driver_disconnect_error_policy(void)
{
    enum {
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_NOT_FOUND = -5,
        TEST_LIBUSB_ERROR_NOT_SUPPORTED = -12,
        TEST_LIBUSB_ERROR_OTHER = -99
    };

    if (!usb_modeswitch_driver_error_is_disconnect(
            TEST_LIBUSB_ERROR_NO_DEVICE, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_driver_error_is_disconnect(
            0, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_driver_error_is_disconnect(
            1, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_driver_error_is_disconnect(
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_driver_error_is_disconnect(
            TEST_LIBUSB_ERROR_NOT_SUPPORTED, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_driver_error_is_disconnect(
            TEST_LIBUSB_ERROR_OTHER, TEST_LIBUSB_ERROR_NO_DEVICE))
        return fail("only LIBUSB_ERROR_NO_DEVICE must abort driver scanning");

    return 0;
}



static int
test_reset_result_policy(void)
{
    enum {
        TEST_LIBUSB_SUCCESS = 0,
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_NOT_FOUND = -5,
        TEST_LIBUSB_ERROR_NOT_SUPPORTED = -12,
        TEST_LIBUSB_ERROR_TIMEOUT = -7,
        TEST_LIBUSB_ERROR_OTHER = -99
    };

    if (!usb_modeswitch_reset_result_is_successful(
            TEST_LIBUSB_SUCCESS, TEST_LIBUSB_SUCCESS,
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        !usb_modeswitch_reset_result_is_successful(
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_SUCCESS,
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        !usb_modeswitch_reset_result_is_successful(
            TEST_LIBUSB_ERROR_NO_DEVICE, TEST_LIBUSB_SUCCESS,
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_reset_result_is_successful(
            TEST_LIBUSB_ERROR_NOT_SUPPORTED, TEST_LIBUSB_SUCCESS,
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_reset_result_is_successful(
            TEST_LIBUSB_ERROR_TIMEOUT, TEST_LIBUSB_SUCCESS,
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_reset_result_is_successful(
            TEST_LIBUSB_ERROR_OTHER, TEST_LIBUSB_SUCCESS,
            TEST_LIBUSB_ERROR_NOT_FOUND, TEST_LIBUSB_ERROR_NO_DEVICE))
        return fail("reset success must require success or an actual detach/re-enumeration result");

    return 0;
}

static int
test_reset_terminal_error_policy(void)
{
    enum {
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_NOT_FOUND = -5,
        TEST_LIBUSB_ERROR_NOT_SUPPORTED = -12,
        TEST_LIBUSB_ERROR_OTHER = -99
    };

    if (!usb_modeswitch_reset_error_is_terminal(
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_SUPPORTED) ||
        !usb_modeswitch_reset_error_is_terminal(
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_SUPPORTED) ||
        !usb_modeswitch_reset_error_is_terminal(
            TEST_LIBUSB_ERROR_NOT_SUPPORTED,
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_SUPPORTED) ||
        usb_modeswitch_reset_error_is_terminal(
            TEST_LIBUSB_ERROR_OTHER,
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_SUPPORTED) ||
        usb_modeswitch_reset_error_is_terminal(
            -6,
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_SUPPORTED) ||
        usb_modeswitch_reset_error_is_terminal(
            0,
            TEST_LIBUSB_ERROR_NOT_FOUND,
            TEST_LIBUSB_ERROR_NO_DEVICE,
            TEST_LIBUSB_ERROR_NOT_SUPPORTED))
        return fail("reset retry policy must stop only for re-enumeration/disconnect/unsupported errors");

    return 0;
}


static int
test_transfer_disconnect_error_policy(void)
{
    enum {
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_PIPE = -9,
        TEST_LIBUSB_ERROR_TIMEOUT = -7,
        TEST_LIBUSB_ERROR_OTHER = -99
    };

    if (!usb_modeswitch_transfer_error_is_disconnect(
            TEST_LIBUSB_ERROR_NO_DEVICE, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_transfer_error_is_disconnect(
            0, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_transfer_error_is_disconnect(
            8, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_transfer_error_is_disconnect(
            TEST_LIBUSB_ERROR_PIPE, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_transfer_error_is_disconnect(
            TEST_LIBUSB_ERROR_TIMEOUT, TEST_LIBUSB_ERROR_NO_DEVICE) ||
        usb_modeswitch_transfer_error_is_disconnect(
            TEST_LIBUSB_ERROR_OTHER, TEST_LIBUSB_ERROR_NO_DEVICE))
        return fail("only LIBUSB_ERROR_NO_DEVICE must stop the MobileAction sequence");

    return 0;
}


static int
test_bulk_read_stall_retry_budget_policy(void)
{
    enum {
        TEST_LIBUSB_TRANSFER_STALL = 4,
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_PIPE = -9,
        TEST_LIBUSB_ERROR_TIMEOUT = -7
    };
    int retries;

    if (!usb_modeswitch_bulk_read_error_is_stall(
            TEST_LIBUSB_ERROR_PIPE, TEST_LIBUSB_ERROR_PIPE) ||
        usb_modeswitch_bulk_read_error_is_stall(
            TEST_LIBUSB_TRANSFER_STALL, TEST_LIBUSB_ERROR_PIPE) ||
        usb_modeswitch_bulk_read_error_is_stall(
            TEST_LIBUSB_ERROR_NO_DEVICE, TEST_LIBUSB_ERROR_PIPE) ||
        usb_modeswitch_bulk_read_error_is_stall(
            TEST_LIBUSB_ERROR_TIMEOUT, TEST_LIBUSB_ERROR_PIPE) ||
        usb_modeswitch_bulk_read_error_is_stall(
            0, TEST_LIBUSB_ERROR_PIPE))
        return fail("synchronous bulk stalls must be recognized only as LIBUSB_ERROR_PIPE");

    retries = 1;
    if (!usb_modeswitch_bulk_read_retry_available(
            TEST_LIBUSB_ERROR_PIPE, TEST_LIBUSB_ERROR_PIPE, &retries) ||
        retries != 0)
        return fail("a response PIPE must consume exactly one retry");
    if (usb_modeswitch_bulk_read_retry_available(
            TEST_LIBUSB_ERROR_PIPE, TEST_LIBUSB_ERROR_PIPE, &retries) ||
        retries != 0)
        return fail("response retry budget must not permit a second retry");

    retries = 1;
    if (usb_modeswitch_bulk_read_retry_available(
            TEST_LIBUSB_TRANSFER_STALL, TEST_LIBUSB_ERROR_PIPE, &retries) ||
        usb_modeswitch_bulk_read_retry_available(
            TEST_LIBUSB_ERROR_NO_DEVICE, TEST_LIBUSB_ERROR_PIPE, &retries) ||
        usb_modeswitch_bulk_read_retry_available(
            TEST_LIBUSB_ERROR_TIMEOUT, TEST_LIBUSB_ERROR_PIPE, &retries) ||
        usb_modeswitch_bulk_read_retry_available(
            0, TEST_LIBUSB_ERROR_PIPE, &retries) ||
        retries != 1)
        return fail("non-PIPE errors must not consume the response retry budget");

    if (usb_modeswitch_bulk_read_retry_available(
            TEST_LIBUSB_ERROR_PIPE, TEST_LIBUSB_ERROR_PIPE, NULL))
        return fail("NULL retry-budget state must be rejected");

    return 0;
}


static int
test_bulk_write_completion_policy(void)
{
    enum {
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_PIPE = -9,
        TEST_LIBUSB_ERROR_TIMEOUT = -7
    };

    if (!usb_modeswitch_bulk_write_is_complete(64, 64) ||
        !usb_modeswitch_bulk_write_is_complete(1, 1))
        return fail("a full-length bulk write was rejected");
    if (usb_modeswitch_bulk_write_is_complete(0, 64) ||
        usb_modeswitch_bulk_write_is_complete(63, 64) ||
        usb_modeswitch_bulk_write_is_complete(65, 64))
        return fail("a zero, short or oversized bulk write was accepted");
    if (usb_modeswitch_bulk_write_is_complete(
            TEST_LIBUSB_ERROR_NO_DEVICE, 64) ||
        usb_modeswitch_bulk_write_is_complete(
            TEST_LIBUSB_ERROR_PIPE, 64) ||
        usb_modeswitch_bulk_write_is_complete(
            TEST_LIBUSB_ERROR_TIMEOUT, 64))
        return fail("a negative bulk write error was accepted");
    if (usb_modeswitch_bulk_write_is_complete(0, 0) ||
        usb_modeswitch_bulk_write_is_complete(1, -1))
        return fail("a zero or negative requested write length was accepted");

    return 0;
}


static int
test_bulk_read_completion_policy(void)
{
    enum {
        TEST_LIBUSB_ERROR_NO_DEVICE = -4,
        TEST_LIBUSB_ERROR_PIPE = -9,
        TEST_LIBUSB_ERROR_TIMEOUT = -7
    };

    if (!usb_modeswitch_bulk_read_is_complete(13, 13))
        return fail("a full 13-byte command-status response was rejected");
    if (usb_modeswitch_bulk_read_is_complete(0, 13) ||
        usb_modeswitch_bulk_read_is_complete(1, 13) ||
        usb_modeswitch_bulk_read_is_complete(12, 13) ||
        usb_modeswitch_bulk_read_is_complete(14, 13))
        return fail("a short, empty or oversized command-status response was accepted");
    if (usb_modeswitch_bulk_read_is_complete(
            TEST_LIBUSB_ERROR_NO_DEVICE, 13) ||
        usb_modeswitch_bulk_read_is_complete(
            TEST_LIBUSB_ERROR_PIPE, 13) ||
        usb_modeswitch_bulk_read_is_complete(
            TEST_LIBUSB_ERROR_TIMEOUT, 13))
        return fail("a negative response-read error was accepted");
    if (usb_modeswitch_bulk_read_is_complete(0, 0) ||
        usb_modeswitch_bulk_read_is_complete(1, -1))
        return fail("a zero or negative requested response length was accepted");

    return 0;
}


static int
test_config_parameter_capacity_policy(void)
{
    if (!usb_modeswitch_config_parameter_slot_available(0U, 50U) ||
        !usb_modeswitch_config_parameter_slot_available(49U, 50U) ||
        usb_modeswitch_config_parameter_slot_available(50U, 50U) ||
        usb_modeswitch_config_parameter_slot_available(51U, 50U) ||
        usb_modeswitch_config_parameter_slot_available(0U, 0U))
        return fail("configuration parameter storage limit was misclassified");

    return 0;
}


static int
test_config_source_uniqueness_policy(void)
{
    if (!usb_modeswitch_config_source_is_allowed(0) ||
        usb_modeswitch_config_source_is_allowed(1) ||
        usb_modeswitch_config_source_is_allowed(2) ||
        usb_modeswitch_config_source_is_allowed(-1))
        return fail("multiple or invalid config-source counts were accepted");

    return 0;
}


static int
test_config_string_copy_policy(void)
{
    char destination[8] = "KEEP";
    char seven_bytes[] = "1234567";

    if (usb_modeswitch_copy_config_string(
            destination, sizeof(destination), "1234567") != 0 ||
        strcmp(destination, seven_bytes) != 0)
        return fail("maximum fitting config string was not copied");

    strcpy(destination, "KEEP");
    if (usb_modeswitch_copy_config_string(
            destination, sizeof(destination), "12345678") == 0 ||
        strcmp(destination, "KEEP") != 0)
        return fail("oversized config string was accepted or changed destination");

    if (usb_modeswitch_copy_config_string(destination, sizeof(destination),
                                           NULL) == 0 ||
        usb_modeswitch_copy_config_string(destination, 0U, "x") == 0 ||
        usb_modeswitch_copy_config_string(NULL, sizeof(destination), "x") == 0)
        return fail("invalid config string copy arguments were accepted");

    return 0;
}


static int
test_device_descriptor_scan_failure_policy(void)
{
    if (!usb_modeswitch_device_scan_result_is_error(
            USB_MODESWITCH_DEVICE_SCAN_ERROR) ||
        usb_modeswitch_device_scan_result_is_error(0) ||
        usb_modeswitch_device_scan_result_is_error(1))
        return fail("incomplete device scan was confused with a valid device count");
    if (!usb_modeswitch_device_descriptor_query_failed(-5) ||
        usb_modeswitch_device_descriptor_query_failed(0))
        return fail("libusb descriptor query status was classified incorrectly");
    if (usb_modeswitch_scan_error_status(-5) != -5 ||
        usb_modeswitch_scan_error_status(0) != USB_MODESWITCH_SCAN_STRUCTURE_ERROR)
        return fail("configuration descriptor failure status was not preserved or synthesized");

    return 0;
}


static int
test_device_list_result_validation(void)
{
    int devices[1] = { 1 };

    if (!usb_modeswitch_device_list_is_valid(0, devices) ||
        !usb_modeswitch_device_list_is_valid(1, devices))
        return fail("valid empty/non-empty libusb device-list results were rejected");
    if (usb_modeswitch_device_list_is_valid(-1, devices) ||
        usb_modeswitch_device_list_is_valid(0, NULL) ||
        usb_modeswitch_device_list_is_valid(1, NULL))
        return fail("failed or NULL libusb device-list results were accepted");

    return 0;
}


static int
test_mbim_device_match_policy(void)
{
    if (!usb_modeswitch_mbim_device_matches(
            0, 1, 2, 8, 9, 0x1234, 0x5678, 0x1234, 0x5678))
        return fail("default MBIM search rejected a matching VID/PID without bus restriction");
    if (usb_modeswitch_mbim_device_matches(
            0, 1, 2, 8, 9, 0x9999, 0x5678, 0x1234, 0x5678) ||
        usb_modeswitch_mbim_device_matches(
            0, 1, 2, 8, 9, 0x1234, 0x9999, 0x1234, 0x5678))
        return fail("default MBIM search accepted a different VID/PID");
    if (!usb_modeswitch_mbim_device_matches(
            1, 8, 9, 8, 9, 0x1234, 0x5678, 0x1234, 0x5678))
        return fail("bus/device MBIM search rejected the requested device");
    if (usb_modeswitch_mbim_device_matches(
            1, 7, 9, 8, 9, 0x1234, 0x5678, 0x1234, 0x5678) ||
        usb_modeswitch_mbim_device_matches(
            1, 8, 10, 8, 9, 0x1234, 0x5678, 0x1234, 0x5678))
        return fail("bus/device MBIM search accepted a different bus or address");

    return 0;
}


static int
test_numeric_option_parser_policy(void)
{
    long parsed = 77;

    if (usb_modeswitch_parse_integer("1234", 16, 0, 0xffff,
                                     &parsed) != 0 || parsed != 0x1234)
        return fail("hexadecimal numeric input was not parsed");
    if (usb_modeswitch_parse_integer("0xffff", 16, 0, 0xffff,
                                     &parsed) != 0 || parsed != 0xffff)
        return fail("prefixed hexadecimal maximum was rejected");
    if (usb_modeswitch_parse_integer("-1", 16, -1, 0xffff,
                                     &parsed) != 0 || parsed != -1)
        return fail("negative optional sentinel was rejected");
    if (usb_modeswitch_parse_integer("2147483647", 10, 0, INT_MAX,
                                     &parsed) != 0 || parsed != INT_MAX)
        return fail("maximum signed int value was rejected");

    parsed = 77;
    if (usb_modeswitch_parse_integer("", 10, 0, INT_MAX, &parsed) == 0 ||
        parsed != 77)
        return fail("empty numeric input was accepted or changed the output");
    if (usb_modeswitch_parse_integer("123junk", 10, 0, INT_MAX,
                                     &parsed) == 0 || parsed != 77)
        return fail("numeric input with a suffix was accepted");
    if (usb_modeswitch_parse_integer("123 ", 10, 0, INT_MAX,
                                     &parsed) == 0 || parsed != 77)
        return fail("numeric input with trailing whitespace was accepted");
    if (usb_modeswitch_parse_integer(" 123", 10, 0, INT_MAX,
                                     &parsed) == 0 || parsed != 77)
        return fail("numeric input with leading space was accepted or changed the output");
    if (usb_modeswitch_parse_integer("\t123", 10, 0, INT_MAX,
                                     &parsed) == 0 || parsed != 77)
        return fail("numeric input with leading tab was accepted or changed the output");
    if (usb_modeswitch_parse_integer("65536", 10, 0, 0xffff,
                                     &parsed) == 0 || parsed != 77)
        return fail("out-of-range USB ID was accepted");
    if (usb_modeswitch_parse_integer("-2", 16, -1, 0xffff,
                                     &parsed) == 0 || parsed != 77)
        return fail("value below the optional sentinel was accepted");
    if (usb_modeswitch_parse_integer("999999999999999999999999999999999999",
                                     10, 0, LONG_MAX, &parsed) == 0 ||
        parsed != 77)
        return fail("strtol overflow was accepted or changed the output");
    if (usb_modeswitch_parse_integer(NULL, 10, 0, INT_MAX, &parsed) == 0 ||
        usb_modeswitch_parse_integer("1", 1, 0, INT_MAX, &parsed) == 0 ||
        usb_modeswitch_parse_integer("1", 10, 5, 4, &parsed) == 0 ||
        usb_modeswitch_parse_integer("1", 10, 0, INT_MAX, NULL) == 0)
        return fail("invalid numeric parser arguments were accepted");

    return 0;
}


static int
test_release_delay_split_policy(void)
{
    unsigned int seconds, microseconds;

    if (usb_modeswitch_split_milliseconds(0, &seconds, &microseconds) != 0 ||
        seconds != 0 || microseconds != 0)
        return fail("zero millisecond delay was not split correctly");
    if (usb_modeswitch_split_milliseconds(999, &seconds, &microseconds) != 0 ||
        seconds != 0 || microseconds != 999000U)
        return fail("sub-second delay was not split correctly");
    if (usb_modeswitch_split_milliseconds(1000, &seconds, &microseconds) != 0 ||
        seconds != 1 || microseconds != 0)
        return fail("one-second delay was not split correctly");
    if (usb_modeswitch_split_milliseconds(INT_MAX, &seconds,
                                          &microseconds) != 0 ||
        seconds != (unsigned int)(INT_MAX / 1000) ||
        microseconds != (unsigned int)(INT_MAX % 1000) * 1000U)
        return fail("maximum int delay overflowed while being split");
    if (usb_modeswitch_split_milliseconds(-1, &seconds, &microseconds) == 0 ||
        usb_modeswitch_split_milliseconds(1, NULL, &microseconds) == 0 ||
        usb_modeswitch_split_milliseconds(1, &seconds, NULL) == 0)
        return fail("invalid millisecond split arguments were accepted");

    return 0;
}


static int
test_mbim_scan_error_result_policy(void)
{
    if (!usb_modeswitch_mbim_scan_failed(USB_MODESWITCH_MBIM_SCAN_ERROR) ||
        usb_modeswitch_mbim_scan_failed(-1) ||
        usb_modeswitch_mbim_scan_failed(0) ||
        usb_modeswitch_mbim_scan_failed(2))
        return fail("MBIM scan error result was confused with a normal no-match result");
    if (!usb_modeswitch_mbim_match_allowed(0) ||
        usb_modeswitch_mbim_match_allowed(1) ||
        usb_modeswitch_mbim_match_allowed(-1))
        return fail("MBIM configuration match was accepted after an incomplete scan");

    return 0;
}


static int
test_dispatcher_eval_result_policy(void)
{
    enum {
        TEST_JIM_OK = 0,
        TEST_JIM_ERR = 1,
        TEST_JIM_RETURN = 2,
        TEST_JIM_BREAK = 3,
        TEST_JIM_CONTINUE = 4,
        TEST_JIM_SIGNAL = 5,
        TEST_JIM_EXIT = 6
    };

    if (usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_OK, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 0 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_ERR, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 1 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_EXIT, TEST_JIM_ERR, TEST_JIM_EXIT, 7, 0, 1) != 7 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_EXIT, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 0 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_RETURN, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 0 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_BREAK, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 0 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_CONTINUE, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 0 ||
        usb_modeswitch_dispatcher_eval_exit_status(
            TEST_JIM_SIGNAL, TEST_JIM_ERR, TEST_JIM_EXIT, 0, 0, 1) != 0)
        return fail("Jim Tcl error/exit status mapping did not preserve interpreter semantics");

    return 0;
}


static int
test_dispatcher_tcl_argument_serialization(void)
{
    static const char payload[] = "}; puts INJECTED; set argv {";
    static const char hex_digits[] = "0123456789abcdef";
    char encoded[sizeof(payload) * 4U + 8U];
    char small[3] = { 'x', 'y', '\0' };
    char original[sizeof(small)];
    size_t used = 0;
    size_t small_used = 2;
    size_t payload_length = strlen(payload);
    size_t i;
    int high, low, j;

    encoded[0] = '\0';
    if (usb_modeswitch_append_tcl_argument(encoded, sizeof(encoded),
                                           &used, payload) != 0)
        return fail("Tcl injection payload could not be serialized");
    if (used != payload_length * 4U + 3U || encoded[0] != '"' ||
        encoded[used - 2U] != '"' || encoded[used - 1U] != ' ' ||
        encoded[used] != '\0')
        return fail("Tcl argument serialization boundaries were incorrect");

    for (i = 0; i < payload_length; i++) {
        size_t offset = 1U + i * 4U;

        if (encoded[offset] != '\\' || encoded[offset + 1U] != 'x')
            return fail("Tcl argument byte was not represented as a hex escape");
        high = -1;
        low = -1;
        for (j = 0; j < 16; j++) {
            if (hex_digits[j] == encoded[offset + 2U])
                high = j;
            if (hex_digits[j] == encoded[offset + 3U])
                low = j;
        }
        if (high < 0 || low < 0 ||
            (unsigned char)payload[i] != (unsigned char)((high << 4) | low))
            return fail("Tcl argument serialization did not preserve an input byte");
    }

    memcpy(original, small, sizeof(small));
    if (usb_modeswitch_append_tcl_argument(small, sizeof(small),
                                           &small_used, "z") == 0 ||
        small_used != 2U || memcmp(small, original, sizeof(small)) != 0)
        return fail("Tcl argument capacity failure modified the existing list");

    if (usb_modeswitch_append_tcl_argument(NULL, 1U, &used, "x") == 0 ||
        usb_modeswitch_append_tcl_argument(encoded, sizeof(encoded), NULL, "x") == 0 ||
        usb_modeswitch_append_tcl_argument(encoded, sizeof(encoded), &used, NULL) == 0)
        return fail("invalid Tcl argument serialization inputs were accepted");

    return 0;
}


static int
test_original_device_probe_result_policy(void)
{
    const int success = 0;
    const int no_device = -4;
    const int busy = -6;
    const int access = -3;

    if (usb_modeswitch_original_device_probe_result(
            success, success, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_PRESENT)
        return fail("successful claim/release must confirm the original device remains present");
    if (usb_modeswitch_original_device_probe_result(
            no_device, success, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_VANISHED)
        return fail("NO_DEVICE from claim must confirm disappearance");
    if (usb_modeswitch_original_device_probe_result(
            busy, success, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_ERROR ||
        usb_modeswitch_original_device_probe_result(
            access, success, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_ERROR)
        return fail("BUSY and ACCESS claim errors must not be treated as disappearance");
    if (usb_modeswitch_original_device_probe_result(
            success, no_device, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_VANISHED)
        return fail("NO_DEVICE from release must confirm disappearance");
    if (usb_modeswitch_original_device_probe_result(
            success, busy, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_ERROR)
        return fail("non-disconnect release errors must not confirm disappearance");
    if (usb_modeswitch_original_device_probe_result(
            1, success, success, no_device) !=
        USB_MODESWITCH_ORIGINAL_PROBE_ERROR)
        return fail("unexpected positive libusb status must fail closed");
    return 0;
}



static int
test_configuration_already_active_secondary_action_policy(void)
{
	if (!usb_modeswitch_configuration_already_active_is_terminal(0, 0, 0))
		return fail("already-active configuration without follow-up work must remain a no-op");
	if (usb_modeswitch_configuration_already_active_is_terminal(1, 0, 0) ||
	    usb_modeswitch_configuration_already_active_is_terminal(0, 1, 0) ||
	    usb_modeswitch_configuration_already_active_is_terminal(0, 0, 1) ||
	    usb_modeswitch_configuration_already_active_is_terminal(1, 1, 1))
		return fail("already-active configuration must preserve requested follow-up USB actions");
	return 0;
}



int
main(void)
{
    struct guarded_message guarded;
    struct guarded_message original;
    char maximum[MESSAGE_CAPACITY];
    char oversized[MESSAGE_CAPACITY + 1];
    char small[8];

    if (test_sigterm_handler_uses_async_safe_termination() != 0)
        return 1;
    puts("USB modeswitch SIGTERM handler async-safe termination policy: PASS");

    memset(&guarded, 0, sizeof(guarded));
    guarded.before = 0xa5;
    guarded.after = 0x5a;
    if (usb_modeswitch_copy_message_argument(guarded.value,
                                             sizeof(guarded.value), "") != 0 ||
        guarded.value[0] != '\0')
        return fail("empty message argument was rejected");

    memset(maximum, 'M', sizeof(maximum) - 1);
    maximum[sizeof(maximum) - 1] = '\0';
    if (usb_modeswitch_copy_message_argument(guarded.value,
                                             sizeof(guarded.value), maximum) != 0)
        return fail("maximum 1023-byte argument was rejected");
    if (memcmp(guarded.value, maximum, sizeof(maximum)) != 0)
        return fail("maximum-size copy was not NUL-terminated exactly at the boundary");
    if (guarded.before != 0xa5 || guarded.after != 0x5a)
        return fail("maximum-size copy crossed a destination guard");

    memset(oversized, 'X', sizeof(oversized) - 1);
    oversized[sizeof(oversized) - 1] = '\0';
    memset(guarded.value, 0x6b, sizeof(guarded.value));
    original = guarded;
    if (usb_modeswitch_copy_message_argument(guarded.value,
                                             sizeof(guarded.value), oversized) == 0)
        return fail("1024-byte argument was accepted by a 1024-byte destination");
    if (memcmp(&guarded, &original, sizeof(guarded)) != 0)
        return fail("rejected oversized argument modified destination or guards");

    memset(small, 'S', sizeof(small));
    if (usb_modeswitch_copy_message_argument(small, sizeof(small), "1234567") != 0 ||
        small[7] != '\0')
        return fail("small destination maximum was not handled");
    memset(small, 'S', sizeof(small));
    if (usb_modeswitch_copy_message_argument(small, sizeof(small), "12345678") == 0)
        return fail("small destination overflow was accepted");
    if (small[0] != 'S' || small[7] != 'S')
        return fail("small rejected argument modified destination");

    if (usb_modeswitch_copy_message_argument(NULL, sizeof(small), "x") == 0 ||
        usb_modeswitch_copy_message_argument(small, 0, "x") == 0 ||
        usb_modeswitch_copy_message_argument(small, sizeof(small), NULL) == 0)
        return fail("invalid destination/source arguments were accepted");

    {
        struct guarded_config_line {
            unsigned char before;
            char value[MESSAGE_CAPACITY];
            unsigned char after;
        } line, original;
        char maximum_line[MESSAGE_CAPACITY];
        char oversized_line[MESSAGE_CAPACITY + 1];
        char small_line[8];

        memset(&line, 0, sizeof(line));
        line.before = 0xa5;
        line.after = 0x5a;
        memset(maximum_line, 'C', sizeof(maximum_line) - 1);
        maximum_line[sizeof(maximum_line) - 1] = '\0';
        if (usb_modeswitch_copy_config_line(line.value, sizeof(line.value),
                                            maximum_line) != 0)
            return fail("1023-byte embedded configuration line was rejected");
        if (memcmp(line.value, maximum_line, sizeof(maximum_line)) != 0 ||
            line.before != 0xa5 || line.after != 0x5a)
            return fail("maximum embedded configuration line was not copied safely");

        memset(oversized_line, 'L', sizeof(oversized_line) - 1);
        oversized_line[sizeof(oversized_line) - 1] = '\0';
        memset(line.value, 0x6b, sizeof(line.value));
        original = line;
        if (usb_modeswitch_copy_config_line(line.value, sizeof(line.value),
                                            oversized_line) == 0)
            return fail("1024-byte embedded configuration line was accepted");
        if (memcmp(&line, &original, sizeof(line)) != 0)
            return fail("rejected oversized configuration line modified destination or guards");

        memset(small_line, 'S', sizeof(small_line));
        if (usb_modeswitch_copy_config_line(small_line, sizeof(small_line),
                                            "1234567") != 0 ||
            small_line[7] != '\0')
            return fail("small embedded configuration line boundary failed");
        memset(small_line, 'S', sizeof(small_line));
        if (usb_modeswitch_copy_config_line(small_line, sizeof(small_line),
                                            "12345678") == 0 ||
            small_line[0] != 'S' || small_line[7] != 'S')
            return fail("oversized small configuration line changed its destination");

        if (usb_modeswitch_copy_config_line(NULL, sizeof(small_line), "x") == 0 ||
            usb_modeswitch_copy_config_line(small_line, 0, "x") == 0 ||
            usb_modeswitch_copy_config_line(small_line, sizeof(small_line), NULL) == 0)
            return fail("invalid embedded configuration copy arguments were accepted");
    }

    {
        char maximum_line[MESSAGE_CAPACITY];
        char maximum_newline[MESSAGE_CAPACITY + 1];
        char oversized_line[MESSAGE_CAPACITY + 2];

        memset(maximum_line, 'F', sizeof(maximum_line) - 1);
        maximum_line[sizeof(maximum_line) - 1] = '\0';
        memcpy(maximum_newline, maximum_line, sizeof(maximum_line) - 1);
        maximum_newline[sizeof(maximum_line) - 1] = '\n';
        maximum_newline[sizeof(maximum_newline) - 1] = '\0';
        memset(oversized_line, 'O', sizeof(oversized_line) - 2);
        oversized_line[sizeof(oversized_line) - 2] = '\n';
        oversized_line[sizeof(oversized_line) - 1] = '\0';

        if (check_config_file_line(maximum_line, sizeof(maximum_line) - 1,
                                   1, MESSAGE_CAPACITY - 1) != 0)
            return 1;
        if (check_config_file_line(maximum_newline,
                                   sizeof(maximum_newline) - 1,
                                   1, MESSAGE_CAPACITY - 1) != 0)
            return 1;
        if (check_config_file_line(oversized_line,
                                   sizeof(oversized_line) - 1,
                                   -2, 0) != 0)
            return 1;
        if (check_config_file_line("", 0, 0, 0) != 0)
            return 1;
    }

    if (check_embedded_nul_line_consumes_remainder() != 0)
        return 1;

    {
        static const char config_line[] = "DefaultVendor=1234";
        char *copy;

        allocation_should_fail = 1;
        allocation_requested = 0;
        if (usb_modeswitch_duplicate_string(config_line,
                                                  test_config_allocator) != NULL ||
            allocation_requested != sizeof(config_line))
            return fail("configuration line OOM was not returned as a NULL allocation");

        allocation_should_fail = 0;
        allocation_requested = 0;
        copy = usb_modeswitch_duplicate_string(config_line,
                                                    test_config_allocator);
        if (copy == NULL || allocation_requested != sizeof(config_line) ||
            strcmp(copy, config_line) != 0) {
            free(copy);
            return fail("configuration line duplicate did not preserve its full NUL-terminated input");
        }
        free(copy);
        if (usb_modeswitch_duplicate_string(NULL, test_config_allocator) != NULL ||
            usb_modeswitch_duplicate_string(config_line, NULL) != NULL)
            return fail("invalid configuration line allocator/source was accepted");
    }


    {
        struct guarded_product_id {
            unsigned char before;
            char value[5];
            unsigned char after;
        } product, original;
        char short_value[4] = { 'S', 'S', 'S', 'S' };

        if (!usb_modeswitch_usb_id_is_valid(0) ||
            !usb_modeswitch_usb_id_is_valid(0xffff) ||
            usb_modeswitch_usb_id_is_valid(-1) ||
            usb_modeswitch_usb_id_is_valid(0x10000) ||
            !usb_modeswitch_class_is_valid(0) ||
            !usb_modeswitch_class_is_valid(0xff) ||
            usb_modeswitch_class_is_valid(-1) ||
            usb_modeswitch_class_is_valid(0x100))
            return fail("USB descriptor field-width policy accepted an invalid value");

        memset(&product, 0, sizeof(product));
        product.before = 0xa5;
        product.after = 0x5a;
        if (usb_modeswitch_format_usb_id(product.value,
                                         sizeof(product.value), 0) != 0 ||
            strcmp(product.value, "0000") != 0 ||
            product.before != 0xa5 || product.after != 0x5a)
            return fail("zero product ID did not format within the guarded buffer");
        if (usb_modeswitch_format_usb_id(product.value,
                                         sizeof(product.value), 0x1234) != 0 ||
            strcmp(product.value, "1234") != 0 ||
            usb_modeswitch_format_usb_id(product.value,
                                         sizeof(product.value), 0xffff) != 0 ||
            strcmp(product.value, "ffff") != 0 ||
            product.before != 0xa5 || product.after != 0x5a)
            return fail("valid 16-bit product ID boundary did not format safely");

        memset(product.value, 0x6b, sizeof(product.value));
        original = product;
        if (usb_modeswitch_format_usb_id(product.value,
                                         sizeof(product.value), -1) == 0 ||
            memcmp(&product, &original, sizeof(product)) != 0 ||
            usb_modeswitch_format_usb_id(product.value,
                                         sizeof(product.value), 0x10000) == 0 ||
            memcmp(&product, &original, sizeof(product)) != 0)
            return fail("negative or oversized product ID modified the guarded buffer");
        if (usb_modeswitch_format_usb_id(short_value,
                                         sizeof(short_value), 0x1234) == 0 ||
            memcmp(short_value, "SSSS", sizeof(short_value)) != 0 ||
            usb_modeswitch_format_usb_id(NULL, sizeof(product.value), 1) == 0)
            return fail("undersized or NULL product-list destination was accepted");
    }

    if (test_configuration_already_active_secondary_action_policy() != 0)
        return 1;
    puts("USB modeswitch already-active configuration preserves follow-up actions: PASS");
    if (test_original_device_probe_result_policy() != 0)
        return 1;
    puts("USB modeswitch original device success-probe policy: PASS");
    if (test_dispatcher_tcl_argument_serialization() != 0)
        return 1;
    if (test_detach_driver_altsetting_preflight_policy() != 0)
        return 1;
    puts("USB modeswitch all-interface alternate-setting preflight policy: PASS");
    if (test_driver_disconnect_error_policy() != 0)
        return 1;
    puts("USB modeswitch disconnected-device driver error policy: PASS");
    if (test_reset_terminal_error_policy() != 0 ||
        test_reset_result_policy() != 0)
        return 1;
    puts("USB modeswitch reset terminal-error and outcome policy: PASS");
    if (test_transfer_disconnect_error_policy() != 0)
        return 1;
    puts("USB modeswitch transfer disconnect error policy: PASS");
    if (test_bulk_read_stall_retry_budget_policy() != 0)
        return 1;
    puts("USB modeswitch synchronous bulk endpoint-stall policy: PASS");
    if (test_bulk_write_completion_policy() != 0)
        return 1;
    puts("USB modeswitch complete bulk-write policy: PASS");
    if (test_bulk_read_completion_policy() != 0)
        return 1;
    puts("USB modeswitch complete command-status read policy: PASS");
    if (test_config_parameter_capacity_policy() != 0)
        return 1;
    puts("USB modeswitch config parameter capacity policy: PASS");
    if (test_config_source_uniqueness_policy() != 0)
        return 1;
    puts("USB modeswitch config source uniqueness policy: PASS");
    if (test_config_string_copy_policy() != 0)
        return 1;
    puts("USB modeswitch bounded config string copy policy: PASS");
    if (test_device_descriptor_scan_failure_policy() != 0)
        return 1;
    puts("USB modeswitch device descriptor scan failure policy: PASS");
    puts("USB modeswitch configuration descriptor scan failure policy: PASS");
    if (test_device_list_result_validation() != 0)
        return 1;
    puts("USB modeswitch libusb device-list result policy: PASS");
    if (test_numeric_option_parser_policy() != 0 ||
        test_release_delay_split_policy() != 0)
        return 1;
    puts("USB modeswitch strict numeric option and delay policy: PASS");
    if (test_mbim_device_match_policy() != 0)
        return 1;
    puts("USB modeswitch MBIM VID/PID and bus-device match policy: PASS");
    if (test_mbim_scan_error_result_policy() != 0)
        return 1;
    puts("USB modeswitch MBIM scan error result policy: PASS");
    if (test_dispatcher_eval_result_policy() != 0)
        return 1;
    puts("USB modeswitch dispatcher evaluation result policy: PASS");
    puts("USB modeswitch dispatcher Tcl argv serialization policy: PASS");
    puts("USB modeswitch message and embedded/file-config bounds regression: PASS");
    puts("USB modeswitch 16-bit USB ID and product-list formatting policy: PASS");
    puts("USB modeswitch config-line allocation failure policy: PASS");
    if (test_message_buffer_allocation_is_atomic() != 0)
        return 1;
    puts("USB modeswitch message-buffer partial allocation cleanup policy: PASS");
    if (test_first_interface_altsetting_validation() != 0)
        return 1;
    puts("USB modeswitch first-interface descriptor bounds policy: PASS");
    puts("USB modeswitch active configuration descriptor bounds policy: PASS");
    return 0;
}

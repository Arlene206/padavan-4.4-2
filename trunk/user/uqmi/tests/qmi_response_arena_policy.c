#include <assert.h>
#include <stdio.h>
#include "../uqmi-response-arena-policy.h"

static void
test_exact_capacity_and_zero_length_reservations(void)
{
        size_t offset = 99, next_used = 88;
        assert(uqmi_qmi_response_arena_reserve(2048, 0, 2048, &offset, &next_used) == 0);
        assert(offset == 0 && next_used == 2048);
        assert(uqmi_qmi_response_arena_reserve(2048, 2048, 0, &offset, &next_used) == 0);
        assert(offset == 2048 && next_used == 2048);
}

static void
test_byte_reservation_rejects_overflow_and_bad_state(void)
{
        size_t offset = 17, next_used = 23;
        assert(uqmi_qmi_response_arena_reserve(2048, 0, 2049, &offset, &next_used) == -1);
        assert(offset == 17 && next_used == 23);
        assert(uqmi_qmi_response_arena_reserve(2048, 2049, 0, &offset, &next_used) == -1);
        assert(offset == 17 && next_used == 23);
        assert(uqmi_qmi_response_arena_reserve(2048, 0, (size_t)-1, &offset, &next_used) == -1);
        assert(offset == 17 && next_used == 23);
        assert(uqmi_qmi_response_arena_reserve(2048, 0, 1, NULL, &next_used) == -1);
}

static void
test_string_reservation_includes_terminating_nul(void)
{
        size_t offset, next_used;
        assert(uqmi_qmi_response_arena_reserve(2048, 0, 2047 + 1, &offset, &next_used) == 0);
        assert(next_used == 2048);
        assert(uqmi_qmi_response_arena_reserve(2048, 0, 2048 + 1, &offset, &next_used) == -1);
}

static void
test_array_reservation_checks_multiplication_before_advancing(void)
{
        size_t offset = 7, next_used = 9;
        assert(uqmi_qmi_response_arena_reserve_array(2048, 0, 256, 8, &offset, &next_used) == 0);
        assert(offset == 0 && next_used == 2048);
        offset = 7; next_used = 9;
        assert(uqmi_qmi_response_arena_reserve_array(2048, 0, 257, 8, &offset, &next_used) == -1);
        assert(offset == 7 && next_used == 9);
        assert(uqmi_qmi_response_arena_reserve_array(2048, 0, (size_t)-1, 2, &offset, &next_used) == -1);
        assert(offset == 7 && next_used == 9);
        assert(uqmi_qmi_response_arena_reserve_array(2048, 0, 1, 0, &offset, &next_used) == -1);
        assert(uqmi_qmi_response_arena_reserve_array(2048, 2048, 0, 8, &offset, &next_used) == 0);
        assert(offset == 2048 && next_used == 2048);
}

int
main(void)
{
        test_exact_capacity_and_zero_length_reservations();
        test_byte_reservation_rejects_overflow_and_bad_state();
        test_string_reservation_includes_terminating_nul();
        test_array_reservation_checks_multiplication_before_advancing();
        puts("uqmi checked response-arena allocation policy: PASS");
        return 0;
}

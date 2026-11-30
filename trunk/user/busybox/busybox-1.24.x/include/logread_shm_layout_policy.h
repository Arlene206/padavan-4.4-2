#ifndef LOGREAD_SHM_LAYOUT_POLICY_H
#define LOGREAD_SHM_LAYOUT_POLICY_H
#include <stddef.h>
#include <stdint.h>
/* syslogd reserves one NUL byte after the advertised data ring. */
static inline int logread_shm_segment_size_valid(size_t segment_size, size_t data_offset)
{
    size_t data_size;
    if (segment_size <= data_offset || segment_size - data_offset <= 1)
        return 0;
    data_size = segment_size - data_offset - 1;
    return data_size <= (size_t)INT32_MAX;
}
static inline int logread_shm_header_valid(size_t segment_size, size_t data_offset,
                                           int32_t data_size, int32_t tail)
{
    size_t expected_data_size;
    if (!logread_shm_segment_size_valid(segment_size, data_offset))
        return 0;
    expected_data_size = segment_size - data_offset - 1;
    if (data_size <= 0 || (size_t)data_size != expected_data_size)
        return 0;
    return tail >= 0 && tail < data_size;
}
static inline int logread_shm_cursor_valid(unsigned cursor, int32_t data_size)
{
    return data_size > 0 && cursor < (unsigned)data_size;
}
static inline int logread_shm_sentinel_valid(char sentinel)
{
    return sentinel == '\0';
}
#endif /* LOGREAD_SHM_LAYOUT_POLICY_H */

#ifndef RSTATS_SPEED_RING_POLICY_H
#define RSTATS_SPEED_RING_POLICY_H
#include <errno.h>
#include <stdint.h>
/*
 * Compute a byte-counter delta for one interface sampling interval.
 * An ifindex change starts a new counter epoch: bytes accumulated before
 * the new baseline must not be attributed to the just-ended interval.
 * Recognize the historical 32-bit counter wrap range, including rollover.
 */
static inline uint64_t
rstats_speed_counter_delta(uint64_t current, uint64_t previous,
                           int baseline_reset)
{
  if (baseline_reset)
    return 0;
  if (current >= previous)
    return current - previous;
  if (previous <= 0xffffffffULL && previous > 0x70000000ULL)
    return (0xffffffffULL - previous) + 1U + current;
  return 0;
}

/* Bound speed-history catch-up to the ring capacity, independent of elapsed time. */
static inline int
rstats_speed_ring_window(int current_tail, long ticks, int capacity,
                         int *first_slot, int *slot_count, int *last_slot)
{
  int advance;
  int until_wrap;
  if (capacity <= 0 || current_tail < 0 || current_tail >= capacity ||
      ticks < 0 || !first_slot || !slot_count || !last_slot) {
    errno = EINVAL;
    return -1;
  }
  *first_slot = current_tail == capacity - 1 ? 0 : current_tail + 1;
  *slot_count = ticks >= (long)capacity ? capacity : (int)ticks;
  advance = (int)(ticks % (long)capacity);
  until_wrap = capacity - current_tail;
  *last_slot = advance >= until_wrap ? advance - until_wrap :
                                      current_tail + advance;
  return 0;
}
/* Check before narrowing or adding a long gap to the int skip counter. */
static inline int
rstats_speed_gap_expired(int skipped, long ticks, int capacity)
{
  if (capacity <= 0 || skipped < 0 || skipped >= capacity || ticks < 0) {
    errno = EINVAL;
    return -1;
  }
  if (ticks >= (long)capacity)
    return 1;
  return skipped >= capacity - (int)ticks;
}
#endif /* RSTATS_SPEED_RING_POLICY_H */

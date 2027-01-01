#ifndef RAETH_LRO_STATS_POLICY_H
#define RAETH_LRO_STATS_POLICY_H

/*
 * LRO statistics are reset to zero before the first packet and can also be
 * cleared through the proc write handler. Reading during either window must
 * not divide by zero or fault the kernel.
 */
static inline int
raeth_lro_average_aggregation(int aggregated, int flushed)
{
	if (flushed <= 0)
		return 0;

	return aggregated / flushed;
}

#endif /* RAETH_LRO_STATS_POLICY_H */

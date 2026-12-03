#ifndef MTK_ESW_STORM_RATE_POLICY_H
#define MTK_ESW_STORM_RATE_POLICY_H

/*
 * The MTK ESW CLI documents a 0..1000 Mbps broadcast storm-rate range.
 * Reject invalid UAPI values instead of silently turning storm control off
 * or programming a clamped rate.
 */
#define MTK_ESW_STORM_RATE_MAX_MBPS 1000U

static inline int
mtk_esw_storm_rate_is_valid(unsigned int rate_mbps)
{
	return rate_mbps <= MTK_ESW_STORM_RATE_MAX_MBPS;
}

#endif /* MTK_ESW_STORM_RATE_POLICY_H */

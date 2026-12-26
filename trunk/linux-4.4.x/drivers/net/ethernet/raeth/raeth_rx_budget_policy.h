#ifndef RAETH_RX_BUDGET_POLICY_H
#define RAETH_RX_BUDGET_POLICY_H

/*
 * NAPI receive loops must not consume more than their assigned budget.
 * A zero/negative budget permits no RX work.
 */
static inline int
raeth_rx_budget_exhausted(int processed, int budget)
{
	return budget <= 0 || processed >= budget;
}

#endif /* RAETH_RX_BUDGET_POLICY_H */

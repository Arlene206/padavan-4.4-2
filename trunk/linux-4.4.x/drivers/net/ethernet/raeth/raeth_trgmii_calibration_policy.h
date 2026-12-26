/* SPDX-License-Identifier: GPL-2.0 */
#ifndef RAETH_TRGMII_CALIBRATION_POLICY_H
#define RAETH_TRGMII_CALIBRATION_POLICY_H

/*
 * The RX clock calibration sweeps a 7-bit delay field in four-step
 * increments on the widest supported path. Permit a complete 32-step
 * sweep, including slow silicon, but never let a stuck training result
 * monopolize Ethernet initialization indefinitely.
 */
#define RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS 32U

/*
 * Start one outer training iteration. Return zero without changing the
 * counter when the caller must fail closed; otherwise consume one attempt.
 */
static inline int
raeth_trgmii_calibration_attempt_begin(unsigned int *attempts)
{
	if (!attempts ||
	    *attempts >= RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS)
		return 0;

	++*attempts;
	return 1;
}

#endif /* RAETH_TRGMII_CALIBRATION_POLICY_H */

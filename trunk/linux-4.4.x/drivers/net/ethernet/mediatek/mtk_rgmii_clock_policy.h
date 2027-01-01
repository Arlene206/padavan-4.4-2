#ifndef MTK_RGMII_CLOCK_POLICY_H
#define MTK_RGMII_CLOCK_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

struct mtk_rgmii_clock_ops {
	int (*prepare)(void *context);
	int (*set_rate)(void *context, unsigned long rate);
	int (*rollback)(void *context);
	void (*publish)(void *context, unsigned int speed);
};

/*
 * Publish dependent RGMII timing registers only after the PLL accepts its
 * target rate. Compensate both a failed selector update and a failed PLL
 * update while retaining the original error separately from rollback status.
 */
static inline int
mtk_rgmii_clock_configure(unsigned long rate, unsigned int speed,
			  const struct mtk_rgmii_clock_ops *ops,
			  void *context, int *rollback_status)
{
	int status;
	int compensation_status;

	if (rollback_status)
		*rollback_status = 0;
	if (!ops || !ops->prepare || !ops->set_rate || !ops->rollback ||
	    !ops->publish)
		return -EINVAL;

	status = ops->prepare(context);
	if (status != 0) {
		compensation_status = ops->rollback(context);
		if (rollback_status)
			*rollback_status = compensation_status;
		return status;
	}

	status = ops->set_rate(context, rate);
	if (status != 0) {
		compensation_status = ops->rollback(context);
		if (rollback_status)
			*rollback_status = compensation_status;
		return status;
	}

	ops->publish(context, speed);
	return 0;
}

#endif

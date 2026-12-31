/*
 * Validate and apply MTK ESW speed/flow-control modes.
 * UAPI: link speed in bits 0..3; flow control in bits 8..9.
 */
#ifndef MTK_ESW_LINK_MODE_POLICY_H
#define MTK_ESW_LINK_MODE_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

#define MTK_ESW_LINK_MODE_SPEED_MASK 0x0000000fU
#define MTK_ESW_LINK_MODE_FLOW_MASK  0x00000300U
#define MTK_ESW_LINK_MODE_VALID_MASK \
	(MTK_ESW_LINK_MODE_SPEED_MASK | MTK_ESW_LINK_MODE_FLOW_MASK)

#define MTK_ESW_LINK_MODE_REG_CONTROL       0U
#define MTK_ESW_LINK_MODE_REG_ADVERTISEMENT 4U
#define MTK_ESW_LINK_MODE_REG_GIGABIT       9U
#define MTK_ESW_LINK_MODE_GIGABIT_MASK      ((1U << 9) | (1U << 8))
#define MTK_ESW_LINK_MODE_AUTONEG_ENABLE    (1U << 12)
#define MTK_ESW_LINK_MODE_AUTONEG_RESTART   (1U << 9)
#define MTK_ESW_LINK_MODE_POWER_DOWN        (1U << 11)

/* UAPI boolean selectors must be exactly 0 or 1; do not normalize aliases. */
static inline int
mtk_esw_boolean_selector_is_valid(unsigned int value)
{
	return value == 0U || value == 1U;
}

/*
 * The static cache is not proof that hardware programming succeeded. Skip
 * a repeated request only after a complete MDIO programming sequence.
 */
static inline int
mtk_esw_link_mode_cache_matches(unsigned int applied,
				unsigned int cached_mode,
				unsigned int requested_mode)
{
	return applied == 1U && cached_mode == requested_mode;
}

static inline int
mtk_esw_link_mode_is_valid(unsigned int link_mode)
{
	unsigned int speed = link_mode & MTK_ESW_LINK_MODE_SPEED_MASK;
	unsigned int flow = (link_mode & MTK_ESW_LINK_MODE_FLOW_MASK) >> 8;

	if (link_mode & ~MTK_ESW_LINK_MODE_VALID_MASK)
		return 0;
	if (speed > 9U && speed != 15U)
		return 0;
	return flow <= 2U;
}

/* All I/O callbacks return zero on success and a negative errno on failure. */
struct mtk_esw_link_mode_io {
	int (*read)(void *context, unsigned int phy_addr,
		    unsigned int reg, unsigned int *value);
	int (*write)(void *context, unsigned int phy_addr,
		     unsigned int reg, unsigned int value);
	void (*delay_ms)(void *context, unsigned int milliseconds);
	void (*delay_us)(void *context, unsigned int microseconds);
};

static inline int
mtk_esw_link_mode_io_error(int status)
{
	return status < 0 ? status : -EIO;
}

/*
 * Program PHY registers in order and stop at the first MDIO failure. The
 * caller must publish its cached link mode only after this function succeeds;
 * leaving the cache unchanged allows a later request to retry partial writes.
 */
static inline int
mtk_esw_link_mode_program(unsigned int phy_addr, unsigned int advertisement,
			 unsigned int control, int gigabit_enabled,
			 int power_enabled,
			 const struct mtk_esw_link_mode_io *io,
			 void *context)
{
	unsigned int gigabit_control = 0;
	int status;

	if (!io || !io->read || !io->write || !io->delay_ms ||
	    (gigabit_enabled != 0 && gigabit_enabled != 1) ||
	    (power_enabled != 0 && power_enabled != 1))
		return -EINVAL;

	status = io->read(context, phy_addr, MTK_ESW_LINK_MODE_REG_GIGABIT,
			  &gigabit_control);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	if (gigabit_enabled)
		gigabit_control |= MTK_ESW_LINK_MODE_GIGABIT_MASK;
	else
		gigabit_control &= ~MTK_ESW_LINK_MODE_GIGABIT_MASK;

	status = io->write(context, phy_addr, MTK_ESW_LINK_MODE_REG_GIGABIT,
			   gigabit_control);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	status = io->write(context, phy_addr,
			   MTK_ESW_LINK_MODE_REG_ADVERTISEMENT,
			   advertisement);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	if (power_enabled) {
		if (!(control & MTK_ESW_LINK_MODE_AUTONEG_ENABLE)) {
			/* Forced modes power-cycle the PHY before applying control. */
			control |= MTK_ESW_LINK_MODE_POWER_DOWN;
			status = io->write(context, phy_addr,
					   MTK_ESW_LINK_MODE_REG_CONTROL, control);
			if (status != 0)
				return mtk_esw_link_mode_io_error(status);
			io->delay_ms(context, 500U);
			control &= ~MTK_ESW_LINK_MODE_POWER_DOWN;
		} else {
			control |= MTK_ESW_LINK_MODE_AUTONEG_RESTART;
		}
	} else {
		control |= MTK_ESW_LINK_MODE_POWER_DOWN;
	}

	status = io->write(context, phy_addr, MTK_ESW_LINK_MODE_REG_CONTROL,
			   control);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	return 0;
}


#define MTK_ESW_MAC_TABLE_PHY              0x1fU
#define MTK_ESW_JUMBO_MAX_RX_MASK          0x3fU
#define MTK_ESW_JUMBO_MAX_RX_9K            (9U << 2)
#define MTK_ESW_JUMBO_RX_ENABLE            0x3U
#define MTK_ESW_JUMBO_RX_DISABLE           0x1U

/*
 * Preserve unrelated GMACCR bits and never write a fabricated register value
 * when an MDIO read fails. The caller publishes its cached mode only on success.
 */
static inline int
mtk_esw_jumbo_frames_apply(unsigned int reg, int enabled,
			   const struct mtk_esw_link_mode_io *io,
			   void *context)
{
	unsigned int value = 0;
	int status;

	if (!io || !io->read || !io->write ||
	    (enabled != 0 && enabled != 1))
		return -EINVAL;

	status = io->read(context, MTK_ESW_MAC_TABLE_PHY, reg, &value);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	value &= ~MTK_ESW_JUMBO_MAX_RX_MASK;
	value |= MTK_ESW_JUMBO_MAX_RX_9K;
	value |= enabled ? MTK_ESW_JUMBO_RX_ENABLE :
		MTK_ESW_JUMBO_RX_DISABLE;

	status = io->write(context, MTK_ESW_MAC_TABLE_PHY, reg, value);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	return 0;
}
#define MTK_ESW_MAC_TABLE_REG              0x80U
#define MTK_ESW_MAC_TABLE_BUSY_MASK        (1U << 15)
#define MTK_ESW_MAC_TABLE_CLEAR_ALL        0x8002U
#define MTK_ESW_MAC_TABLE_CLEAR_STATIC     0x8602U
#define MTK_ESW_MAC_TABLE_POLL_LIMIT       200U
#define MTK_ESW_MAC_TABLE_POLL_DELAY_US   100U
#define MTK_ESW_VLAN_TABLE_REG             0x90U
#define MTK_ESW_VLAN_TABLE_BUSY_MASK       (1U << 31)
#define MTK_ESW_VLAN_TABLE_POLL_LIMIT      200U
#define MTK_ESW_VLAN_TABLE_POLL_DELAY_US   100U
#define MTK_ESW_VLAN_TABLE_INVALID_MASK     (1U << 16)
#define MTK_ESW_VLAN_ENTRY_VALID_MASK       (1U << 0)

/* A failed status read is UNKNOWN, never proof that the table is idle. */
static inline int
mtk_esw_mac_table_clear(int static_only,
			const struct mtk_esw_link_mode_io *io,
			void *context)
{
	unsigned int atc_value = 0;
	unsigned int i;
	int status;

	if (!io || !io->read || !io->write || !io->delay_us ||
	    (static_only != 0 && static_only != 1))
		return -EINVAL;

	status = io->write(context, MTK_ESW_MAC_TABLE_PHY,
			   MTK_ESW_MAC_TABLE_REG,
			   static_only ? MTK_ESW_MAC_TABLE_CLEAR_STATIC :
			   MTK_ESW_MAC_TABLE_CLEAR_ALL);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	for (i = 0; i < MTK_ESW_MAC_TABLE_POLL_LIMIT; ++i) {
		io->delay_us(context, MTK_ESW_MAC_TABLE_POLL_DELAY_US);
		atc_value = 0;
		status = io->read(context, MTK_ESW_MAC_TABLE_PHY,
				  MTK_ESW_MAC_TABLE_REG, &atc_value);
		if (status != 0)
			return mtk_esw_link_mode_io_error(status);
		if (!(atc_value & MTK_ESW_MAC_TABLE_BUSY_MASK))
			return 0;
	}

	return -ETIMEDOUT;
}


/*
 * A failed VTCR write/read is never treated as an idle table. Keep the
 * caller's VLAN-pool bookkeeping unchanged unless the switch confirms that
 * the command completed.
 */
static inline int
mtk_esw_vlan_table_write(unsigned int vtcr_reg, unsigned int command,
			 unsigned int vid,
			 const struct mtk_esw_link_mode_io *io, void *context)
{
	unsigned int value = 0;
	unsigned int poll;
	int status;

	if (!io || !io->read || !io->write || !io->delay_us ||
	    (command != 1U && command != 2U) || vid > 4095U)
		return -EINVAL;

	status = io->write(context, MTK_ESW_MAC_TABLE_PHY, vtcr_reg,
			   (command << 12) | vid | MTK_ESW_VLAN_TABLE_BUSY_MASK);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	for (poll = 0; poll < MTK_ESW_VLAN_TABLE_POLL_LIMIT; ++poll) {
		io->delay_us(context, MTK_ESW_VLAN_TABLE_POLL_DELAY_US);
		value = 0;
		status = io->read(context, MTK_ESW_MAC_TABLE_PHY, vtcr_reg,
				  &value);
		if (status != 0)
			return mtk_esw_link_mode_io_error(status);
		if (!(value & MTK_ESW_VLAN_TABLE_BUSY_MASK))
			return 0;
	}

	return -ETIMEDOUT;
}


/*
 * Read the previous VLAN row before replacement. VTCR function zero is
 * RD_VID; the hardware INVALID flag and VAWD1.VALID both fail closed.
 */
static inline int
mtk_esw_vlan_entry_snapshot(unsigned int vawd1_reg, unsigned int vawd2_reg,
			    unsigned int vtcr_reg, unsigned int vid,
			    unsigned int *vawd1, unsigned int *vawd2,
			    int *entry_valid,
			    const struct mtk_esw_link_mode_io *io, void *context)
{
	unsigned int vtcr_value = 0;
	unsigned int poll;
	int status;

	if (!vawd1 || !vawd2 || !entry_valid || !io || !io->read ||
	    !io->write || !io->delay_us || vid > 4095U)
		return -EINVAL;

	*vawd1 = 0U;
	*vawd2 = 0U;
	*entry_valid = 0;

	status = io->write(context, MTK_ESW_MAC_TABLE_PHY, vtcr_reg,
			   vid | MTK_ESW_VLAN_TABLE_BUSY_MASK);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	for (poll = 0; poll < MTK_ESW_VLAN_TABLE_POLL_LIMIT; ++poll) {
		io->delay_us(context, MTK_ESW_VLAN_TABLE_POLL_DELAY_US);
		vtcr_value = 0U;
		status = io->read(context, MTK_ESW_MAC_TABLE_PHY, vtcr_reg,
				  &vtcr_value);
		if (status != 0)
			return mtk_esw_link_mode_io_error(status);
		if (!(vtcr_value & MTK_ESW_VLAN_TABLE_BUSY_MASK))
			break;
	}

	if (poll == MTK_ESW_VLAN_TABLE_POLL_LIMIT)
		return -ETIMEDOUT;

	if (vtcr_value & MTK_ESW_VLAN_TABLE_INVALID_MASK)
		return 0;

	status = io->read(context, MTK_ESW_MAC_TABLE_PHY, vawd1_reg, vawd1);
	if (status != 0) {
		/* The callback may have written a partial value before failing. */
		*vawd1 = 0U;
		*vawd2 = 0U;
		return mtk_esw_link_mode_io_error(status);
	}

	status = io->read(context, MTK_ESW_MAC_TABLE_PHY, vawd2_reg, vawd2);
	if (status != 0) {
		/* Never expose half of a VLAN row as a usable snapshot. */
		*vawd1 = 0U;
		*vawd2 = 0U;
		return mtk_esw_link_mode_io_error(status);
	}

	*entry_valid = ((*vawd1 & MTK_ESW_VLAN_ENTRY_VALID_MASK) != 0U);
	if (!*entry_valid) {
		*vawd1 = 0U;
		*vawd2 = 0U;
	}

	return 0;
}


/*
 * A VLAN entry is not published until both data words and the VTCR command
 * complete successfully. A failed stage stops subsequent writes so callers
 * can retain their software pool state and retry the entry.
 */
static inline int
mtk_esw_vlan_entry_apply(unsigned int vawd1_reg, unsigned int vawd2_reg,
			 unsigned int vtcr_reg, unsigned int vid,
			 unsigned int vawd1, unsigned int vawd2,
			 const struct mtk_esw_link_mode_io *io, void *context)
{
	int status;

	if (!io || !io->read || !io->write || !io->delay_us || vid > 4095U)
		return -EINVAL;

	status = io->write(context, MTK_ESW_MAC_TABLE_PHY, vawd1_reg, vawd1);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	status = io->write(context, MTK_ESW_MAC_TABLE_PHY, vawd2_reg, vawd2);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	return mtk_esw_vlan_table_write(vtcr_reg, 1U, vid, io, context);
}


/*
 * A failed VLAN-row restore requires a later table cleanup. A port-only
 * restore failure must not schedule deletion of a successfully restored row.
 */
static inline int
mtk_esw_vlan_restore_needs_cleanup(int restore_status)
{
	return restore_status != 0;
}

/*
 * Create VLAN state atomically from the caller's point of view: snapshot,
 * write the row, then configure ports. Any partial port failure restores both.
 */
struct mtk_esw_vlan_create_transaction_io {
	int (*snapshot)(void *context);
	int (*apply_vlan)(void *context);
	int (*apply_ports)(void *context);
	int (*restore_ports)(void *context);
	int (*restore_vlan)(void *context);
	void (*rollback_failed)(void *context, int port_status, int vlan_status);
};

static inline int
mtk_esw_vlan_create_transaction(
	const struct mtk_esw_vlan_create_transaction_io *ops, void *context)
{
	int status;
	int port_restore_status;
	int vlan_restore_status;

	if (!ops || !ops->snapshot || !ops->apply_vlan || !ops->apply_ports ||
	    !ops->restore_ports || !ops->restore_vlan || !ops->rollback_failed)
		return -EINVAL;

	status = ops->snapshot(context);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	status = ops->apply_vlan(context);
	if (status != 0) {
		vlan_restore_status = ops->restore_vlan(context);
		if (vlan_restore_status != 0) {
			vlan_restore_status =
				mtk_esw_link_mode_io_error(vlan_restore_status);
			ops->rollback_failed(context, 0, vlan_restore_status);
		}
		return mtk_esw_link_mode_io_error(status);
	}

	status = ops->apply_ports(context);
	if (status == 0)
		return 0;

	/* Continue the table repair even when one or more port repair writes fail. */
	port_restore_status = ops->restore_ports(context);
	if (port_restore_status != 0)
		port_restore_status =
			mtk_esw_link_mode_io_error(port_restore_status);

	vlan_restore_status = ops->restore_vlan(context);
	if (vlan_restore_status != 0)
		vlan_restore_status =
			mtk_esw_link_mode_io_error(vlan_restore_status);

	if (port_restore_status != 0 || vlan_restore_status != 0)
		ops->rollback_failed(context, port_restore_status,
				     vlan_restore_status);

	return mtk_esw_link_mode_io_error(status);
}


/*
 * Change PHY power only after a successful control-register read. A failed
 * write is returned to the caller and must not be recorded as applied state.
 */
static inline int
mtk_esw_phy_power_set(unsigned int phy_addr, int power_on, int force,
		      int enable_autoneg, const struct mtk_esw_link_mode_io *io,
		      void *context, int *power_changed)
{
	unsigned int control = 0;
	int was_powered_on;
	int status;

	if (!power_changed || !io || !io->read || !io->write ||
	    (power_on != 0 && power_on != 1) ||
	    (force != 0 && force != 1) ||
	    (enable_autoneg != 0 && enable_autoneg != 1))
		return -EINVAL;

	*power_changed = 0;
	status = io->read(context, phy_addr, MTK_ESW_LINK_MODE_REG_CONTROL,
			  &control);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	was_powered_on = !(control & MTK_ESW_LINK_MODE_POWER_DOWN);
	control &= ~(MTK_ESW_LINK_MODE_POWER_DOWN |
		     MTK_ESW_LINK_MODE_AUTONEG_RESTART);
	if (enable_autoneg)
		control |= MTK_ESW_LINK_MODE_AUTONEG_ENABLE;

	if (power_on)
		control |= MTK_ESW_LINK_MODE_AUTONEG_RESTART;
	else
		control |= MTK_ESW_LINK_MODE_POWER_DOWN;

	if (force || was_powered_on != power_on) {
		status = io->write(context, phy_addr,
				   MTK_ESW_LINK_MODE_REG_CONTROL, control);
		if (status != 0)
			return mtk_esw_link_mode_io_error(status);
	}

	*power_changed = (was_powered_on != power_on);
	return 0;
}

/* Preserve the first error while still allowing independent PHYs to run. */
static inline int
mtk_esw_first_error(int first_status, int next_status)
{
	if (first_status != 0)
		return first_status;
	return next_status == 0 ? 0 : mtk_esw_link_mode_io_error(next_status);
}

/*
 * Read one register and normalize callback failures. On failure the caller
 * receives no stale or partially written value.
 */
static inline int
mtk_esw_register_read(unsigned int phy_addr, unsigned int reg,
		      unsigned int *value,
		      const struct mtk_esw_link_mode_io *io, void *context)
{
	int status;

	if (!value)
		return -EINVAL;
	*value = 0U;
	if (!io || !io->read)
		return -EINVAL;
	status = io->read(context, phy_addr, reg, value);
	if (status != 0) {
		*value = 0U;
		return mtk_esw_link_mode_io_error(status);
	}
	return 0;
}

/*
 * Perform a fail-closed masked register update. The caller may publish its
 * software cache only after both the read and write complete successfully.
 */
static inline int
mtk_esw_register_update_bits(unsigned int phy_addr, unsigned int reg,
			     unsigned int clear_mask, unsigned int set_mask,
			     const struct mtk_esw_link_mode_io *io,
			     void *context)
{
	unsigned int value = 0;
	int status;

	if (!io || !io->read || !io->write)
		return -EINVAL;

	status = io->read(context, phy_addr, reg, &value);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	value &= ~clear_mask;
	value |= set_mask;
	status = io->write(context, phy_addr, reg, value);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	return 0;
}

/*
 * Issue one checked register write and normalize callback failures.
 */
static inline int
mtk_esw_register_write(unsigned int phy_addr, unsigned int reg,
                       unsigned int value,
                       const struct mtk_esw_link_mode_io *io, void *context)
{
	int status;

	if (!io || !io->write)
		return -EINVAL;
	status = io->write(context, phy_addr, reg, value);
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);
	return 0;
}


/*
 * Write a per-port register value to every selected switch port. A failed write
 * must not prevent independent ports from being attempted, but any failure
 * keeps the higher-level cached configuration dirty for a later retry.
 */
static inline int
mtk_esw_register_write_ports(unsigned int phy_addr, unsigned int reg_base,
			     unsigned int reg_stride, unsigned int port_count,
			     unsigned int port_mask, unsigned int value,
			     const struct mtk_esw_link_mode_io *io,
			     void *context)
{
	unsigned int port;
	int status, first_error = 0;

	if (!io || !io->write || !reg_stride || !port_count ||
	    port_count > 32U ||
	    (port_count > 1U &&
	     reg_stride > (~0U - reg_base) / (port_count - 1U)))
		return -EINVAL;

	for (port = 0; port < port_count; ++port) {
		if (!(port_mask & (1U << port)))
			continue;

		status = io->write(context, phy_addr,
				   reg_base + reg_stride * port, value);
		if (status != 0)
			first_error = mtk_esw_first_error(first_error, status);
	}

	return first_error;
}

/*
 * Publish requested VLAN rule state only after the caller's complete hardware
 * transition succeeds (including the MAC-table flush). On failure the old
 * snapshot stays dirty so a repeated request retries the programming sequence.
 */
static inline int
mtk_esw_vlan_rules_commit(int status, unsigned int rule_count,
			  const unsigned int *requested,
			  unsigned int *applied)
{
	unsigned int i;

	if (!rule_count || !requested || !applied)
		return -EINVAL;
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	for (i = 0; i < rule_count; ++i)
		applied[i] = requested[i];
	return 0;
}

/*
 * Publish a single applied-state value only after its hardware transition has
 * succeeded. A failed attempt leaves the previous value available to readers.
 */
static inline int
mtk_esw_applied_value_commit(int status, unsigned int requested,
			     unsigned int *applied)
{
	if (!applied)
		return -EINVAL;
	if (status != 0)
		return mtk_esw_link_mode_io_error(status);

	*applied = requested;
	return 0;
}

/*
 * Temporarily replace the requested VLAN rules with the last committed rules
 * while the caller replays the previous hardware configuration. Keep the
 * failed request in a separate buffer so it remains retryable afterward.
 */
static inline int
mtk_esw_vlan_rollback_rules_prepare(unsigned int rule_count,
				    const unsigned int *applied,
				    unsigned int *requested,
				    unsigned int *pending)
{
	unsigned int i;

	if (!rule_count || !applied || !requested || !pending)
		return -EINVAL;

	for (i = 0; i < rule_count; ++i) {
		pending[i] = requested[i];
		requested[i] = applied[i];
	}
	return 0;
}

static inline int
mtk_esw_vlan_rollback_rules_finish(unsigned int rule_count,
				   unsigned int *requested,
				   const unsigned int *pending)
{
	unsigned int i;

	if (!rule_count || !requested || !pending)
		return -EINVAL;

	for (i = 0; i < rule_count; ++i)
		requested[i] = pending[i];
	return 0;
}

/*
 * Bridge/VLAN programming consists of multiple hardware writes. If it fails
 * after isolation programming has started, do not re-enable WAN PHYs against
 * a partially-applied forwarding topology. A power-down failure occurs
 * before any topology write and can still be unwound safely.
 */
static inline int
mtk_esw_bridge_wan_power_restore_allowed(int isolation_attempted,
					int isolation_status,
					int rollback_status)
{
	return !isolation_attempted || isolation_status == 0 ||
	       rollback_status == 0;
}


/*
 * Link-change notifications are coalesced state-refresh hints. The ioctl
 * acknowledges only the generation it successfully copied to userspace;
 * events arriving after the snapshot remain pending for the next poll.
 */
static inline int
mtk_esw_link_change_pending(unsigned int generation,
                            unsigned int acknowledged_generation)
{
    return generation != acknowledged_generation;
}

/* The UAPI mapper uses max_port_id + 1 as its invalid-selector sentinel. */
static inline int
mtk_esw_port_id_is_valid(unsigned int port_id, unsigned int max_port_id)
{
	return port_id <= max_port_id;
}

/* SWAPI VLAN accept modes are the closed enum ALL=0, TAG_ONLY=1, UNTAG_ONLY=2. */
static inline int
mtk_esw_vlan_accept_mode_is_valid(unsigned int accept_mode)
{
	return accept_mode <= 2U;
}

/* Reject unknown UAPI port bits instead of partially applying a mask. */
static inline int
mtk_esw_port_mask_is_valid(unsigned int port_mask, unsigned int valid_mask)
{
	return (port_mask & ~valid_mask) == 0U;
}

/* VLAN untagged ports must be a subset of the VLAN member ports. */
static inline int
mtk_esw_vlan_port_masks_are_valid(unsigned int member_mask,
				  unsigned int untag_mask,
				  unsigned int valid_mask)
{
	return mtk_esw_port_mask_is_valid(member_mask, valid_mask) &&
	       mtk_esw_port_mask_is_valid(untag_mask, valid_mask) &&
	       (untag_mask & ~member_mask) == 0U;
}

/*
 * MT762x stores VLAN FID in a three-bit field. Reject upper and reserved
 * bits in the packed VLAN-create UAPI word before esw_vlan_set() masks them.
 */
static inline int
mtk_esw_vlan_entry_info_is_valid(unsigned int vlan4k_info)
{
	unsigned int vid = vlan4k_info & 0x0FFFU;

	/* VID 4095 is reserved; zero remains the legacy alias for VID 1. */
	return vid <= 4094U &&
	       (vlan4k_info & ~0x00077FFFU) == 0U;
}

/*
 * VLAN rules use VID[11:0], priority[18:16] and tagged[24].
 * All other bits are reserved and must not be silently cached.
 */
static inline int
mtk_esw_vlan_rule_is_valid(unsigned int vlan_rule)
{
	unsigned int vid = vlan_rule & 0xFFFFU;
	unsigned int priority = (vlan_rule >> 16) & 0xFFU;

	return vid <= 4094U && priority <= 7U &&
	       (vlan_rule & ~0x01070FFFU) == 0U;
}

#endif /* MTK_ESW_LINK_MODE_POLICY_H */

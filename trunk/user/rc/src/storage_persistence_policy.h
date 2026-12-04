#ifndef STORAGE_PERSISTENCE_POLICY_H
#define STORAGE_PERSISTENCE_POLICY_H
/* Do not snapshot storage until the optional system-time file was saved. */
static inline int
storage_persistence_mtd_may_run(int system_time_status)
{
	return system_time_status == 0;
}
/* Firmware may be flashed only after both persistence steps succeeded. */
static inline int
storage_persistence_complete(int system_time_status, int mtd_status)
{
	return storage_persistence_mtd_may_run(system_time_status) && mtd_status == 0;
}

/*
 * A zero status is meaningful only when the corresponding teardown ran.
 * Power-off currently skips the regular service, LAN/WAN and logger stop
 * phases; never treat their zero-initialized result variables as verified.
 */
static inline int
storage_persistence_shutdown_services_verified(int shutdown_level,
						 int service_stop_status,
						 int lan_wan_stop_status,
						 int logger_stop_status,
						 int lan_stop_status)
{
	if (shutdown_level != 0 && shutdown_level != 1)
		return 0;
	return service_stop_status == 0 &&
		lan_wan_stop_status == 0 &&
		logger_stop_status == 0 &&
		lan_stop_status == 0;
}

#endif

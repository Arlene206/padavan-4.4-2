#ifndef FUSER_SCAN_POLICY_H
#define FUSER_SCAN_POLICY_H

enum fuser_scan_result {
	FUSER_SCAN_ERROR = -1,
	FUSER_SCAN_EMPTY = 0,
	FUSER_SCAN_MATCH = 1
};

/* An incomplete traversal invalidates any earlier positive matches. */
static inline enum fuser_scan_result
fuser_scan_result_merge(enum fuser_scan_result current,
			enum fuser_scan_result next)
{
	if (current == FUSER_SCAN_ERROR || next == FUSER_SCAN_ERROR)
		return FUSER_SCAN_ERROR;
	if (current == FUSER_SCAN_MATCH || next == FUSER_SCAN_MATCH)
		return FUSER_SCAN_MATCH;
	return FUSER_SCAN_EMPTY;
}

/* fuser -k commits signals only after a complete inventory. */
static inline int
fuser_scan_may_signal(enum fuser_scan_result result)
{
	return result == FUSER_SCAN_MATCH;
}

#endif /* FUSER_SCAN_POLICY_H */

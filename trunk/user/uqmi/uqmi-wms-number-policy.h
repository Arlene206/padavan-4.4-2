#ifndef UQMI_WMS_NUMBER_POLICY_H
#define UQMI_WMS_NUMBER_POLICY_H

/*
 * A TP-Destination-Address/SMSC address may be numeric semi-octets or a
 * GSM 7-bit alphanumeric address. Use the numeric encoding only when every
 * character is a decimal digit; the former >= || <= predicate was always
 * true and sent every alphanumeric address through the BCD encoder.
 */
static inline int
uqmi_wms_number_is_decimal(const char *text)
{
	if (!text)
		return 0;

	for (; *text; ++text)
		if (*text < '0' || *text > '9')
			return 0;

	return 1;
}

#endif /* UQMI_WMS_NUMBER_POLICY_H */

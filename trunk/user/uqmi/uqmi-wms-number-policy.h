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
	if (!text || !text[0])
		return 0;

	/* '+' is the international-number marker consumed by the BCD encoder. */
	if (text[0] == '+') {
		++text;
		if (!text[0])
			return 0;
	}

	for (; *text; ++text)
		if (*text < '0' || *text > '9')
			return 0;

	return 1;
}

static inline int
uqmi_wms_address_has_payload_after_prefix(const char *text)
{
	if (!text || !text[0])
		return 0;
	if (text[0] == '+')
		++text;
	return text[0] != '\0';
}

/*
 * pdu_encode_7bit_str() masks each input byte to seven bits. Reject UTF-8 or
 * other high-bit address bytes rather than silently encoding a different
 * alphanumeric destination/SMSC value.
 */
static inline int
uqmi_wms_address_is_7bit_ascii(const char *text)
{
	const unsigned char *cursor = (const unsigned char *)text;

	if (!cursor)
		return 0;
	for (; *cursor; ++cursor)
		if (*cursor > 0x7fU)
			return 0;
	return 1;
}

#endif /* UQMI_WMS_NUMBER_POLICY_H */

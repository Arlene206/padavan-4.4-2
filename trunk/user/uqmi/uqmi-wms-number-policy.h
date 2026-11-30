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

/*
 * A leading '+' selects international numeric addressing in the PDU encoder.
 * It is valid only when followed by digits; otherwise an alpha destination
 * would accidentally inherit an international TON/NPI before alpha encoding.
 */
static inline int
uqmi_wms_address_has_payload_after_prefix(const char *text)
{
	if (!text || !text[0])
		return 0;
	if (text[0] == '+') {
		++text;
		if (!text[0])
			return 0;
		for (; *text; ++text)
			if (*text < '0' || *text > '9')
				return 0;
	}
	return 1;
}

/*
 * pdu_encode_7bit_str() masks each input byte to seven bits. Reject UTF-8 or
 * other high-bit address bytes rather than silently encoding a different
 * alphanumeric destination/SMSC value.
 */
static inline int
uqmi_wms_address_is_gsm_7bit_identity(const char *text)
{
	const unsigned char *cursor = (const unsigned char *)text;

	if (!cursor)
		return 0;
	for (; *cursor; ++cursor) {
		/*
		 * Only characters whose ASCII and GSM 03.38 default-alphabet codes
		 * are identical are accepted. Symbols such as at-sign, dollar,
		 * left bracket and backslash have different GSM codes.
		 */
		if (*cursor == 0x20U ||
		    (*cursor >= 0x21U && *cursor <= 0x23U) ||
		    (*cursor >= 0x25U && *cursor <= 0x3fU) ||
		    (*cursor >= 0x41U && *cursor <= 0x5aU) ||
		    (*cursor >= 0x61U && *cursor <= 0x7aU))
			continue;
		return 0;
	}
	return 1;
}

/*
 * Encode decimal address digits as low-nibble-first semi-octets. A final
 * odd digit occupies a full byte with 0xf in its unused high nibble.
 * Validate the complete input before writing so malformed suffixes never
 * leave a partially encoded address in the caller's PDU buffer.
 *
 * Returns the number of bytes written, or -1 for invalid input.
 */
static inline int
uqmi_wms_encode_semioctets(unsigned char *dest, const char *digits)
{
	const unsigned char *cursor = (const unsigned char *)digits;
	int len = 0;

	if (!dest || !cursor || !cursor[0])
		return -1;

	for (; *cursor; ++cursor)
		if (*cursor < '0' || *cursor > '9')
			return -1;

	while (*digits) {
		unsigned char value = (unsigned char)(*digits++ - '0');

		if (*digits)
			value |= (unsigned char)((*digits++ - '0') << 4);
		else
			value |= 0xf0U;
		dest[len++] = value;
	}

	return len;
}

#endif /* UQMI_WMS_NUMBER_POLICY_H */

#ifndef WSD_BOOT_INFO_POLICY_H
#define WSD_BOOT_INFO_POLICY_H

/*
 * Boot-info delimiters are ASCII. Never pass a possibly signed char from
 * UTF-8 metadata to ctype isspace(), whose argument must be unsigned char
 * (or EOF).
 */
static inline int
wsd_boot_info_is_space(unsigned char value)
{
	return value == ' ' || (value >= '\t' && value <= '\r');
}

#endif /* WSD_BOOT_INFO_POLICY_H */

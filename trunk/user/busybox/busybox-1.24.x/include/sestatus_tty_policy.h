#ifndef BB_SESTATUS_TTY_POLICY_H
#define BB_SESTATUS_TTY_POLICY_H

/*
 * sestatus -v is also useful in scripts and service contexts without a
 * controlling terminal. xmalloc_ttyname(0) can return NULL in those contexts;
 * never pass that pointer directly to puts().
 */
static inline const char *
sestatus_tty_display_path(const char *tty_path)
{
	return tty_path && tty_path[0] ? tty_path : "(none)";
}

#endif /* BB_SESTATUS_TTY_POLICY_H */

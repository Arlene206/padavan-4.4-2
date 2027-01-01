/*
 * pptpmanager.h
 *
 * Manager function prototype.
 */

#ifndef _PPTPD_PPTPSERVER_H
#define _PPTPD_PPTPSERVER_H

#include <sys/types.h>

void slot_init(int count);
void slot_free();
void slot_set_local(int i, char *ip);
void slot_set_remote(int i, char *ip);
void slot_set_pid(int i, pid_t pid);
int slot_find_by_pid(pid_t pid);
int slot_find_empty();
char *slot_get_local(int i);
char *slot_get_remote(int i);

extern int pptp_manager(int argc, char **argv);

/* Notify pptpd.c when the manager reaps one of its child processes. */
void pptpd_note_child_reaped(pid_t child_pid);

#endif  /* !_PPTPD_PPTPSERVER_H */

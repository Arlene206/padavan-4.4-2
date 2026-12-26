#include <assert.h>
#include <stdio.h>
#include "storage_optware_revoke_policy.h"
int main(void)
{
 assert(!storage_optware_revoke_start_allowed(0,0,0,0,1,0));
 assert(!storage_optware_revoke_start_allowed(1,1,0,0,1,0));
 assert(!storage_optware_revoke_start_allowed(1,0,1,0,1,0));
 assert(!storage_optware_revoke_start_allowed(1,0,0,3,1,0));
 assert(!storage_optware_revoke_start_allowed(1,0,0,1,104,105));
 assert(storage_optware_revoke_start_allowed(1,0,0,1,105,105));
 assert(!storage_optware_revoke_timed_out(129,130));
 assert(storage_optware_revoke_timed_out(130,130));
 assert(storage_optware_revoke_timed_out(131,130));
 assert(!storage_optware_revoke_timed_out(1000,0));
 assert(storage_optware_revoke_group_signal_allowed(0,1));
 assert(!storage_optware_revoke_group_signal_allowed(9,1));
 assert(!storage_optware_revoke_group_signal_allowed(-1,1));
 assert(!storage_optware_revoke_group_signal_allowed(0,0));
 assert(storage_optware_revoke_retry_allowed(1,0));
 assert(!storage_optware_revoke_retry_allowed(0,0));
 assert(!storage_optware_revoke_retry_allowed(1,3));
 assert(storage_optware_revoke_resume_allowed(1,0,0));
 assert(!storage_optware_revoke_resume_allowed(1,1,0));
 assert(!storage_optware_revoke_resume_allowed(1,0,1));
 assert(storage_optware_revoke_authorization_poll_required(1,1,1));
 assert(storage_optware_revoke_authorization_poll_required(1,1,-1));
 assert(!storage_optware_revoke_authorization_poll_required(1,1,0));
 assert(!storage_optware_revoke_authorization_poll_required(0,1,1));
 assert(!storage_optware_revoke_authorization_poll_required(1,0,1));
 puts("Removable Optware revoke ownership, deadline, retry and resume gates: PASS");
 return 0;
}

#ifndef LOGREAD_SHMAT_POLICY_H
#define LOGREAD_SHMAT_POLICY_H

/* shmat() reports failure as (void *) -1; NULL is not the error sentinel. */
static inline int
logread_shmat_result_is_valid(const void *result)
{
    return result != (const void *)-1;
}

#endif /* LOGREAD_SHMAT_POLICY_H */

#ifndef RTL8367C_STATUS_STEPS_POLICY_H
#define RTL8367C_STATUS_STEPS_POLICY_H

typedef int (*rtl8367c_status_step_fn)(void *context, unsigned int step);

/*
 * Run hardware operations in order and preserve the first exact failure.
 * Later writes must not run after an earlier register/MDIO operation fails.
 */
static inline int
rtl8367c_apply_steps_status(void *context, unsigned int step_count,
                            rtl8367c_status_step_fn apply_step)
{
    unsigned int step;
    int status;

    if (!apply_step)
        return -1;

    for (step = 0; step < step_count; ++step) {
        status = apply_step(context, step);
        if (status != 0)
            return status;
    }

    return 0;
}

#endif /* RTL8367C_STATUS_STEPS_POLICY_H */

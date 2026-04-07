#ifndef CEDA_MODULE_H
#define CEDA_MODULE_H

#include "time.h"

#include <stdbool.h>

typedef us_interval_t (*remaining_handler_t)(void);
typedef void (*performance_handler_t)(float *value, const char **unit);

typedef struct CEDAModule {
    /**
     * @brief Initialize module basics.
     *
     * This routine initializes static structures, and prepares basic memory
     * representation of the module.
     * All modules must be initialized, but starting a module could be optional.
     * Example: init video module, but run emulator headless (not implemented)
     *
     * This routine is exported in the public module interface via its .h
     * header, and is called directly by the user in order to populate this
     * struct. Thus, this struct field is special and redundant, and its sole
     * purpose is to document the public module interface organically.
     *
     */
    void (*init)(struct CEDAModule *mod);

    /**
     * @brief Acquire dynamic resources for the module.
     *
     * This routine acquires dynamic resources for the module.
     *
     * Return true if resources have been acquired, false otherwise.
     *
     */
    bool (*start)(void);

    /**
     * @brief Restart a module.
     *
     * This routine is used to implement the "reset" functionality of a module.
     *
     * This routine should perform a suitable module cleanup (eg. release
     * dynamically acquired resources), and then the subsequent proper restart
     * (eg. reinitialize variables, reacquire dynamic resources, etc...).
     *
     * Return true in case of success, false otherwise.
     *
     */
    bool (*restart)(void);

    /**
     * @brief Advance the internal status of the module.
     *
     * Module poll routine is called periodically by the CEDA main loop.
     * This routine must implement the logic to advance the module status,
     * eg. to execute some instructions, or to update the display.
     *
     * A poll routine usually also updates a counter to remember the last time
     * that has been called, in order to avoid re-running code when it is not
     * actually needed, and possibly compute when to yield the host system CPU.
     *
     */
    void (*poll)(void);


    /**
     * @brief Release module dynamic resources to shut it down.
     *
     * After that the cleanup routine has been called, the module can not be
     * used anymore, and the emulator can be shut down safely.
     *
     * Modules which implement this interface, must check internally that
     * their dynamic resources have been correctly acquired, before
     * freeing them.
     *
     */
    void (*cleanup)(void);

} CEDAModule;

#endif // CEDA_MODULE_H

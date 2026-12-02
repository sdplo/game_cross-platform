#include "app.h"
#include "game_bytecode.h"
#include "vm/vm.h"

enum { GAME_BUDGET = 20000 };

static Vm vm;
static const Hal *backend;
static Hal vm_hal;
static uint8_t pending_key;
static bool open;
static const char *error;

static uint8_t take_key(void *context)
{
    (void)context;
    uint8_t key = pending_key;
    pending_key = HAL_KEY_NONE;
    return key;
}

static bool start(const Hal *hal, VmStatus loaded)
{
    if (loaded != VM_OK) {
        error = "Cannot load game bytecode.";
        return false;
    }
    if (!hal->init(hal->context)) {
        error = "Cannot initialize the platform. On Linux, use an interactive terminal of at least 80x25.";
        return false;
    }

    backend = hal;
    vm_hal = *hal;
    vm_hal.poll_key = take_key;
    open = true;
    error = NULL;
    pending_key = HAL_KEY_NONE;
    if (vm_run_init(&vm, &vm_hal, GAME_BUDGET) != VM_OK) {
        error = "Bytecode initialization failed.";
        app_stop();
        return false;
    }
    backend->present(backend->context);
    return true;
}

bool app_start(const Hal *hal)
{
    return start(hal, vm_load_bytes(&vm, game_bytecode, GAME_BYTECODE_SIZE));
}

#ifdef GAME_ENABLE_FILE
bool app_start_file(const Hal *hal, const char *path)
{
    static VmFileStorage storage;
    return start(hal, vm_load_file(&vm, &storage, path));
}
#endif

bool app_tick(void)
{
    if (!open) {
        return false;
    }
    pending_key = backend->poll_key(backend->context);
    if (pending_key == HAL_KEY_QUIT) {
        return false;
    }
    if (vm_run_tick(&vm, &vm_hal, GAME_BUDGET) != VM_OK) {
        error = "Bytecode execution failed.";
        return false;
    }
    backend->present(backend->context);
    return true;
}

void app_stop(void)
{
    if (open) {
        backend->shutdown(backend->context);
        open = false;
    }
}

const char *app_error(void)
{
    return error;
}

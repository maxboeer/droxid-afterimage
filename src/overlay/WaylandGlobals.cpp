#include "overlay/WaylandGlobals.h"

#include <cstring>

#ifdef DOV_HAVE_WAYLAND_CLIENT
#include <wayland-client.h>
#endif

namespace dov {

#ifdef DOV_HAVE_WAYLAND_CLIENT

namespace {

struct Search {
    const char *wanted;
    bool found = false;
};

void onGlobal(void *data, wl_registry *, uint32_t, const char *interface, uint32_t)
{
    auto *search = static_cast<Search *>(data);
    if (std::strcmp(interface, search->wanted) == 0)
        search->found = true;
}

void onGlobalRemove(void *, wl_registry *, uint32_t) {}

const wl_registry_listener registryListener = {onGlobal, onGlobalRemove};

} // namespace

bool WaylandGlobals::isAdvertised(const char *interfaceName)
{
    wl_display *display = wl_display_connect(nullptr);
    if (!display)
        return false;

    Search search{interfaceName};
    wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registryListener, &search);
    // One roundtrip is enough: the compositor announces all globals in
    // response to get_registry.
    wl_display_roundtrip(display);

    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    return search.found;
}

#else

bool WaylandGlobals::isAdvertised(const char *)
{
    return false;
}

#endif

} // namespace dov

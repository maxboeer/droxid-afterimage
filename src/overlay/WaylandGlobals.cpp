// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay/WaylandGlobals.h"

#ifdef AFTERIMAGE_HAVE_WAYLAND_CLIENT
#include <wayland-client.h>

#include <memory>
#include <string_view>
#endif

namespace afterimage {

#ifdef AFTERIMAGE_HAVE_WAYLAND_CLIENT

namespace {

// libwayland-client is a C library: objects are released through functions
// and callbacks receive their context as void *. These wrappers confine both.
struct DisplayDeleter {
    void operator()(wl_display *display) const { wl_display_disconnect(display); }
};
struct RegistryDeleter {
    void operator()(wl_registry *registry) const { wl_registry_destroy(registry); }
};

struct Search {
    std::string_view wanted;
    bool found = false;
};

void onGlobal(void *data, wl_registry *, uint32_t, const char *interface, uint32_t)
{
    auto *search = static_cast<Search *>(data);
    if (search->wanted == interface)
        search->found = true;
}

void onGlobalRemove(void *, wl_registry *, uint32_t) {}

const wl_registry_listener registryListener = {onGlobal, onGlobalRemove};

} // namespace

bool WaylandGlobals::isAdvertised(const char *interfaceName)
{
    const std::unique_ptr<wl_display, DisplayDeleter> display(wl_display_connect(nullptr));
    if (!display)
        return false;
    const std::unique_ptr<wl_registry, RegistryDeleter> registry(wl_display_get_registry(display.get()));
    if (!registry)
        return false;

    Search search{interfaceName};
    wl_registry_add_listener(registry.get(), &registryListener, &search);
    // One roundtrip is enough: the compositor announces all globals in
    // response to get_registry.
    wl_display_roundtrip(display.get());
    return search.found;
}

#else

bool WaylandGlobals::isAdvertised(const char *)
{
    return false;
}

#endif

} // namespace afterimage

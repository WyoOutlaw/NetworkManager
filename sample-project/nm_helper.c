
#include "nm_helper.h"
#include <stdio.h>

NMClient* nm_helper_create_client(void) {
    return nm_client_new(NULL, NULL);
}

void nm_helper_print_devices(NMClient *client) {
    const GPtrArray *devices = nm_client_get_devices(client);

    for (guint i = 0; i < devices->len; i++) {
        NMDevice *device = g_ptr_array_index(devices, i);
        printf("Device: %s\n", nm_device_get_iface(device));
    }
}

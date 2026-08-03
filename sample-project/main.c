
/**
 * @file main.c
 * @brief Example NetworkManager client application
 */

#include <libnm/NetworkManager.h>
#include <stdio.h>

int main() {
    NMClient *client = nm_client_new(NULL, NULL);
    if (!client) {
        printf("Failed to create NMClient\n");
        return 1;
    }

    const GPtrArray *devices = nm_client_get_devices(client);

    for (guint i = 0; i < devices->len; i++) {
        NMDevice *device = g_ptr_array_index(devices, i);
        printf("Device: %s\n", nm_device_get_iface(device));
    }

    g_object_unref(client);
    return 0;
}

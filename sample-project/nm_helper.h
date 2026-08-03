
#ifndef NM_HELPER_H
#define NM_HELPER_H

#include <libnm/NetworkManager.h>

/**
 * @brief Initialize NMClient safely
 */
NMClient* nm_helper_create_client(void);

/**
 * @brief Print device list
 */
void nm_helper_print_devices(NMClient *client);

#endif

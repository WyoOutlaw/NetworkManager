/*
 * nm-monitor.c — NetworkManager LAN monitor using libnm
 *
 * Watches Ethernet and WiFi devices for connect/disconnect events
 * and IPv4/IPv6 address changes. Requires NetworkManager >= 1.0.
 *
 * Build:  make
 * Run:    sudo ./nm-monitor   (or as a user with NM read access)
 */

// #include <nmlib/NetworkManager.h>
#include <NetworkManager.h>
#include <glib.h>
#include <glib/gprintf.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GMainLoop *main_loop;

/* ── helpers ──────────────────────────────────────────────────────────── */

static const char *nm_connectivity_to_string(NMConnectivityState c_state)
{
    switch (c_state) {
    case NM_CONNECTIVITY_UNKNOWN:	return "unknown";
    case NM_CONNECTIVITY_NONE:		return "none";
    case NM_CONNECTIVITY_PORTAL:	return "portal";
    case NM_CONNECTIVITY_LIMITED:	return "limited";
    case NM_CONNECTIVITY_FULL:		return "full";
    default:				return "bad value";
    }
}


static const char *state_str(NMDeviceState s)
{
    switch (s) {
    case NM_DEVICE_STATE_UNKNOWN:      return "unknown";
    case NM_DEVICE_STATE_UNMANAGED:    return "unmanaged";
    case NM_DEVICE_STATE_UNAVAILABLE:  return "unavailable";
    case NM_DEVICE_STATE_DISCONNECTED: return "disconnected";
    case NM_DEVICE_STATE_PREPARE:      return "preparing";
    case NM_DEVICE_STATE_CONFIG:       return "configuring";
    case NM_DEVICE_STATE_NEED_AUTH:    return "need-auth";
    case NM_DEVICE_STATE_IP_CONFIG:    return "ip-config";
    case NM_DEVICE_STATE_IP_CHECK:     return "ip-check";
    case NM_DEVICE_STATE_SECONDARIES:  return "secondaries";
    case NM_DEVICE_STATE_ACTIVATED:    return "activated";
    case NM_DEVICE_STATE_DEACTIVATING: return "deactivating";
    case NM_DEVICE_STATE_FAILED:       return "failed";
    default:                           return "bad value";
    }
}

static const char *reason_str(NMDeviceStateReason r)
{
    switch (r) {
    case NM_DEVICE_STATE_REASON_NONE:                 return "none";
    case NM_DEVICE_STATE_REASON_UNKNOWN:              return "unknown";
    case NM_DEVICE_STATE_REASON_NOW_MANAGED:          return "now-managed";
    case NM_DEVICE_STATE_REASON_NOW_UNMANAGED:        return "now-unmanaged";
    case NM_DEVICE_STATE_REASON_CONFIG_FAILED:        return "config-failed";
    case NM_DEVICE_STATE_REASON_IP_CONFIG_UNAVAILABLE:return "ip-config-unavailable";
    case NM_DEVICE_STATE_REASON_IP_CONFIG_EXPIRED:    return "ip-config-expired";
    case NM_DEVICE_STATE_REASON_NO_SECRETS:           return "no-secrets";
    case NM_DEVICE_STATE_REASON_SUPPLICANT_DISCONNECT:return "supplicant-disconnect";
    case NM_DEVICE_STATE_REASON_CARRIER:              return "carrier";
    case NM_DEVICE_STATE_REASON_CONNECTION_REMOVED:   return "connection-removed";
    case NM_DEVICE_STATE_REASON_USER_REQUESTED:       return "user-requested";
    case NM_DEVICE_STATE_REASON_DEPENDENCY_FAILED:    return "dependency-failed";
    case NM_DEVICE_STATE_REASON_DHCP_FAILED:          return "dhcp-failed";
//    case NM_DEVICE_STATE_REASON_DHCP_EXPIRED:         return "dhcp-expired";
    default:                                          return "other";
    }
}

static const char *devtype_str(NMDeviceType t)
{
    switch (t) {
    case NM_DEVICE_TYPE_ETHERNET: return "ethernet";
    case NM_DEVICE_TYPE_WIFI:     return "wifi";
    case NM_DEVICE_TYPE_BRIDGE:   return "bridge";
    case NM_DEVICE_TYPE_BOND:     return "bond";
    case NM_DEVICE_TYPE_VLAN:     return "vlan";
    case NM_DEVICE_TYPE_TUN:      return "tun";
    default:                      return "other";
    }
}

/* Print a timestamp prefix to stdout. */
static void timestamp(void)
{
    GDateTime *dt = g_date_time_new_now_local();
    gchar *s = g_date_time_format(dt, "%Y-%m-%d %H:%M:%S");
    printf("[%s] ", s);
    g_free(s);
    g_date_time_unref(dt);
}

/* ── IP address printing ──────────────────────────────────────────────── */

static void print_ip4(NMDevice *dev)
{
    NMIPConfig *cfg = nm_device_get_ip4_config(dev);
    if (!cfg) {
        printf("    IPv4 : (none)\n");
        return;
    }

    GPtrArray *addrs = nm_ip_config_get_addresses(cfg);
    if (!addrs || addrs->len == 0) {
        printf("    IPv4 : (none)\n");
        return;
    }
    for (guint i = 0; i < addrs->len; i++) {
        NMIPAddress *a = (NMIPAddress *) addrs->pdata[i];
        printf("    IPv4 : %s/%u\n",
               nm_ip_address_get_address(a),
               nm_ip_address_get_prefix(a));
    }

    /* default gateway */
    const char *gw = nm_ip_config_get_gateway(cfg);
    if (gw)
        printf("    GW4  : %s\n", gw);
}

static void print_ip6(NMDevice *dev)
{
    NMIPConfig *cfg = nm_device_get_ip6_config(dev);
    if (!cfg) {
        printf("    IPv6 : (none)\n");
        return;
    }

    GPtrArray *addrs = nm_ip_config_get_addresses(cfg);
    if (!addrs || addrs->len == 0) {
        printf("    IPv6 : (none)\n");
        return;
    }
    for (guint i = 0; i < addrs->len; i++) {
        NMIPAddress *a = (NMIPAddress *) addrs->pdata[i];
        printf("    IPv6 : %s/%u\n",
               nm_ip_address_get_address(a),
               nm_ip_address_get_prefix(a));
    }

    const char *gw = nm_ip_config_get_gateway(cfg);
    if (gw)
        printf("    GW6  : %s\n", gw);
}

static void print_addresses(NMDevice *dev)
{
    print_ip4(dev);
    print_ip6(dev);
}

/* ── signal callbacks ─────────────────────────────────────────────────── */

static void on_state_changed(NMDevice *dev,
                             NMDeviceState new_state,
                             NMDeviceState old_state,
                             NMDeviceStateReason reason,
                             gpointer user_data G_GNUC_UNUSED)
{
    const char *iface = nm_device_get_iface(dev);

    timestamp();
    printf("%-12s  state  %s → %s  (reason: %s)\n",
           iface,
           state_str(old_state),
           state_str(new_state),
           reason_str(reason));

    if (new_state == NM_DEVICE_STATE_ACTIVATED) {
        printf("  *** connected ***\n");
        print_addresses(dev);
    } else if (new_state == NM_DEVICE_STATE_DISCONNECTED ||
               new_state == NM_DEVICE_STATE_UNAVAILABLE  ||
               new_state == NM_DEVICE_STATE_FAILED) {
        printf("  *** disconnected ***\n");
    }
    fflush(stdout);
}

static void on_ip4_changed(NMDevice *dev,
                           GParamSpec *pspec G_GNUC_UNUSED,
                           gpointer user_data G_GNUC_UNUSED)
{
    timestamp();
    printf("%-12s  IPv4 config changed\n", nm_device_get_iface(dev));
    print_ip4(dev);
    fflush(stdout);
}

static void on_ip6_changed(NMDevice *dev,
                           GParamSpec *pspec G_GNUC_UNUSED,
                           gpointer user_data G_GNUC_UNUSED)
{
    timestamp();
    printf("%-12s  IPv6 config changed\n", nm_device_get_iface(dev));
    print_ip6(dev);
    fflush(stdout);
}

/* ── device management ────────────────────────────────────────────────── */

static gboolean should_monitor(NMDevice *dev)
{
    NMDeviceType t = nm_device_get_device_type(dev);
    return t == NM_DEVICE_TYPE_ETHERNET ||
           t == NM_DEVICE_TYPE_WIFI     ||
           t == NM_DEVICE_TYPE_BRIDGE   ||
           t == NM_DEVICE_TYPE_BOND     ||
           t == NM_DEVICE_TYPE_VLAN;
}

static void attach_device(NMDevice *dev)
{
    if (!should_monitor(dev))
        return;

    const char *iface = nm_device_get_iface(dev);
    NMDeviceType type  = nm_device_get_device_type(dev);
    NMDeviceState state = nm_device_get_state(dev);

    printf("  + %-12s  type=%-10s  state=%s\n",
           iface, devtype_str(type), state_str(state));

    if (state == NM_DEVICE_STATE_ACTIVATED)
        print_addresses(dev);

    g_signal_connect(dev, "state-changed",
                     G_CALLBACK(on_state_changed), NULL);
    g_signal_connect(dev, "notify::ip4-config",
                     G_CALLBACK(on_ip4_changed), NULL);
    g_signal_connect(dev, "notify::ip6-config",
                     G_CALLBACK(on_ip6_changed), NULL);
}

static void on_device_added(NMClient *client G_GNUC_UNUSED,
                            NMDevice *dev,
                            gpointer user_data G_GNUC_UNUSED)
{
    if (!should_monitor(dev))
        return;
    timestamp();
    printf("device added: %s (%s)\n",
           nm_device_get_iface(dev),
           devtype_str(nm_device_get_device_type(dev)));
    attach_device(dev);
    fflush(stdout);
}

static void on_device_removed(NMClient *client G_GNUC_UNUSED,
                              NMDevice *dev,
                              gpointer user_data G_GNUC_UNUSED)
{
    if (!should_monitor(dev))
        return;
    timestamp();
    printf("device removed: %s\n", nm_device_get_iface(dev));
    fflush(stdout);
}

/* ── signal handling ──────────────────────────────────────────────────── */

static void on_unix_signal(int sig G_GNUC_UNUSED)
{
    if (main_loop)
        g_main_loop_quit(main_loop);
}

/* ── main ─────────────────────────────────────────────────────────────── */

int main(void)
{
    GError   *err    = NULL;
    NMClient *client = NULL;
    int       ret    = 0;

    signal(SIGINT,  on_unix_signal);
    signal(SIGTERM, on_unix_signal);

    printf("nm-monitor — NetworkManager LAN monitor\n");
    printf("========================================\n");

    client = nm_client_new(NULL, &err);
    if (!client) {
        fprintf(stderr, "Cannot connect to NetworkManager: %s\n",
                err ? err->message : "(no error)");
        g_clear_error(&err);
        return 1;
    }

    if (!nm_client_get_nm_running(client)) {
        fprintf(stderr, "NetworkManager daemon is not running.\n");
        ret = 1;
    } else {
        printf("NM version : %s\n", nm_client_get_version(client));
        printf("Connectivity: %s\n\n",
               nm_connectivity_to_string(nm_client_get_connectivity(client)));

        printf("Monitored devices:\n");
        const GPtrArray *devs = (const GPtrArray *) nm_client_get_devices(client);
        for (guint i = 0; i < devs->len; i++)
            attach_device((NMDevice *) devs->pdata[i]);

        printf("\nListening for changes (Ctrl-C to quit)...\n\n");
        fflush(stdout);

        g_signal_connect(client, "device-added",
                         G_CALLBACK(on_device_added), NULL);
        g_signal_connect(client, "device-removed",
                         G_CALLBACK(on_device_removed), NULL);

        main_loop = g_main_loop_new(NULL, FALSE);
        g_main_loop_run(main_loop);
        g_main_loop_unref(main_loop);
        main_loop = NULL;

        printf("\nShutting down.\n");
    }

    g_object_unref(client);
    return ret;
}

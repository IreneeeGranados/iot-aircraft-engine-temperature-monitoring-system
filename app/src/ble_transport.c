#include "ble_transport.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/gatt.h>

#include <string.h>
#include <errno.h>

/* =========================================================
 * 1) Custom UUIDs (replace with your final project UUIDs)
 * ========================================================= */
#define BT_UUID_TRANSPORT_SERVICE_VAL \
    BT_UUID_128_ENCODE(0x7a6b1001, 0x9c2a, 0x4c3b, 0x9f1e, 0x0a2b3c4d5e6f)

#define BT_UUID_TRANSPORT_DATA_VAL \
    BT_UUID_128_ENCODE(0x7a6b1002, 0x9c2a, 0x4c3b, 0x9f1e, 0x0a2b3c4d5e6f)

static struct bt_uuid_128 transport_service_uuid = BT_UUID_INIT_128(BT_UUID_TRANSPORT_SERVICE_VAL);
static struct bt_uuid_128 transport_data_uuid    = BT_UUID_INIT_128(BT_UUID_TRANSPORT_DATA_VAL);

/* =========================================================
 * 2) Payload buffer (generic)
 * =========================================================
 * Default ATT_MTU is typically 23 -> notify payload up to 20 bytes.
 * Keep strict for now.
 */
#define BLE_TRANSPORT_MAX_PAYLOAD 20

static uint8_t  g_data[BLE_TRANSPORT_MAX_PAYLOAD];
static uint16_t g_data_len;

/* Connection tracking (like in your sample) */
static struct bt_conn *default_conn;

/* CCC state */
static volatile bool notify_enabled;

/* =========================================================
 * 3) GATT: CCC + Read
 * ========================================================= */
static void data_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    notify_enabled = (value == BT_GATT_CCC_NOTIFY);
    printk("Notifications %s\n", notify_enabled ? "enabled" : "disabled");
}

static ssize_t read_data(struct bt_conn *conn,
                         const struct bt_gatt_attr *attr,
                         void *buf, uint16_t len, uint16_t offset)
{
    /* Return last sent payload */
    return bt_gatt_attr_read(conn, attr, buf, len, offset, g_data, g_data_len);
}

/*
 * Attribute layout:
 * 0: Primary Service
 * 1: Data Char Declaration
 * 2: Data Char Value   <-- we notify this attribute
 * 3: CCC
 */
BT_GATT_SERVICE_DEFINE(transport_svc,
    BT_GATT_PRIMARY_SERVICE(&transport_service_uuid),

    BT_GATT_CHARACTERISTIC(&transport_data_uuid.uuid,
                           BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                           BT_GATT_PERM_READ,
                           read_data, NULL, NULL),

    BT_GATT_CCC(data_ccc_cfg_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

/* =========================================================
 * 4) Connection callbacks (like your sample)
 * ========================================================= */
static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        printk("Connection failed (err 0x%02x)\n", err);
        return;
    }

    printk("Connected\n");

    if (!default_conn) {
        default_conn = bt_conn_ref(conn);
    }
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    printk("Disconnected (reason 0x%02x)\n", reason);

    notify_enabled = false;

    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
};

/* =========================================================
 * 5) Advertising data (like your sample)
 * ========================================================= */

/* If CONFIG_BT_DEVICE_NAME is not set for some reason, fallback */
#ifndef CONFIG_BT_DEVICE_NAME
#define CONFIG_BT_DEVICE_NAME "Zephyr"
#endif

static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    /* Put the name in advertising packet (like your sample) */
    BT_DATA(BT_DATA_NAME_COMPLETE,
            CONFIG_BT_DEVICE_NAME,
            sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static const struct bt_data sd[] = {
    /* Put our service UUID in scan response (like your sample) */
    BT_DATA_BYTES(BT_DATA_UUID128_ALL, BT_UUID_TRANSPORT_SERVICE_VAL),
};

/* =========================================================
 * 6) Public API
 * ========================================================= */
int ble_transport_init(void)
{
    int err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return err;
    }

    /* Connectable advertising parameters (same idea as your sample) */
    static const struct bt_le_adv_param adv_param = BT_LE_ADV_PARAM_INIT(
        BT_LE_ADV_OPT_CONN,         /* Connectable advertising */
        BT_GAP_ADV_FAST_INT_MIN_2,  /* Min interval ~100ms */
        BT_GAP_ADV_FAST_INT_MAX_2,  /* Max interval ~150ms */
        NULL                        /* No peer address */
    );

    err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed to start (err %d)\n", err);
        return err;
    }

    printk("BLE transport advertising started (%s)\n", CONFIG_BT_DEVICE_NAME);
    return 0;
}

int ble_transport_send(const void *data, uint16_t len)
{
    if (!data || len == 0) {
        return -EINVAL;
    }
    if (len > BLE_TRANSPORT_MAX_PAYLOAD) {
        return -EMSGSIZE;
    }

    memcpy(g_data, data, len);
    g_data_len = len;

    /* If not connected or not subscribed, it's not an error */
    if (!default_conn || !notify_enabled) {
        return 0;
    }

    /* Notify the characteristic VALUE attribute (index 2) */
    int err = bt_gatt_notify(default_conn, &transport_svc.attrs[2], g_data, g_data_len);

    /* If connection dropped between check and notify */
    if (err == -ENOTCONN) {
        return 0;
    }

    return err;
}

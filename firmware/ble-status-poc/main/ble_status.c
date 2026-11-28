#include "ble_status.h"
#include "protocol.h"
#include <stdatomic.h>
#include "esp_log.h"
#include "esp_mac.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *tag = "queue_ble";
static const ble_uuid128_t service = BLE_UUID128_INIT(QC_UUID(0xd7));
static const ble_uuid128_t info = BLE_UUID128_INIT(QC_UUID(0xd8));
static const ble_uuid128_t status = BLE_UUID128_INIT(QC_UUID(0xd9));
#ifdef CONFIG_QC_MODULE_SIMULATOR
static const bool simulated = true;
static const char name[] = "QC037-Sim";
#else
static const bool simulated = false;
static const char name[] = "QueueCaller";
#endif
static uint8_t device_id[6];
static atomic_uint snapshot;

// One atomic snapshot for the NimBLE host and the local button/display task.
void queue_ble_update(uint16_t number, bool display_ready) {
    atomic_store(&snapshot, ((unsigned)display_ready << 16) | number);
}

static int read_characteristic(uint16_t conn, uint16_t handle,
                               struct ble_gatt_access_ctxt *ctx, void *arg) {
    if (ctx->op != BLE_GATT_ACCESS_OP_READ_CHR) return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
    uint8_t bytes[QC_INFO_LEN];
    size_t size;
    if (ble_uuid_cmp(ctx->chr->uuid, &info.u) == 0) {
        qc_info(bytes, device_id, simulated);
        size = QC_INFO_LEN;
    } else if (ble_uuid_cmp(ctx->chr->uuid, &status.u) == 0) {
        unsigned value = atomic_load(&snapshot);
        qc_status(bytes, value & 0xffff, value >> 16);
        size = QC_STATUS_LEN;
    } else {
        return BLE_ATT_ERR_ATTR_NOT_FOUND;
    }
    return os_mbuf_append(ctx->om, bytes, size) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static const struct ble_gatt_chr_def characteristics[] = {
    {.uuid = &info.u, .access_cb = read_characteristic, .flags = BLE_GATT_CHR_F_READ},
    {.uuid = &status.u, .access_cb = read_characteristic, .flags = BLE_GATT_CHR_F_READ},
    {0}
};
static const struct ble_gatt_svc_def services[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &service.u, .characteristics = characteristics},
    {0}
};

static void advertise(void);
static int gap_event(struct ble_gap_event *event, void *arg) {
    if (event->type == BLE_GAP_EVENT_DISCONNECT || event->type == BLE_GAP_EVENT_ADV_COMPLETE ||
        (event->type == BLE_GAP_EVENT_CONNECT && event->connect.status != 0)) advertise();
    return 0;
}

static void advertise(void) {
    uint8_t address_type;
    struct ble_hs_adv_fields adv = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .uuids128 = &service, .num_uuids128 = 1, .uuids128_is_complete = 1
    };
    struct ble_hs_adv_fields rsp = {
        .name = (const uint8_t *)name, .name_len = sizeof(name)-1, .name_is_complete = 1
    };
    struct ble_gap_adv_params params = {
        .conn_mode = BLE_GAP_CONN_MODE_UND, .disc_mode = BLE_GAP_DISC_MODE_GEN
    };
    int rc = ble_hs_id_infer_auto(0, &address_type);
    if (!rc) rc = ble_gap_adv_set_fields(&adv);
    if (!rc) rc = ble_gap_adv_rsp_set_fields(&rsp);
    if (!rc) rc = ble_gap_adv_start(address_type, NULL, BLE_HS_FOREVER, &params, gap_event, NULL);
    if (rc) ESP_LOGE(tag, "advertising failed (%d)", rc);
}

static void run_host(void *arg) {
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void queue_ble_start(void) {
    // Keep the local controls running on failure. Never erase existing NVS to recover BLE.
    esp_err_t err = esp_read_mac(device_id, ESP_MAC_BT);
    if (err == ESP_OK) err = nvs_flash_init();
    if (err == ESP_OK) err = nimble_port_init();
    if (err != ESP_OK) {
        ESP_LOGE(tag, "BLE unavailable (%s)", esp_err_to_name(err));
        return;
    }
    ble_svc_gap_init();
    ble_svc_gatt_init();
    int rc = ble_svc_gap_device_name_set(name);
    if (!rc) rc = ble_gatts_count_cfg(services);
    if (!rc) rc = ble_gatts_add_svcs(services);
    if (rc) {
        ESP_LOGE(tag, "GATT setup failed (%d)", rc);
        nimble_port_deinit();
        return;
    }
    ble_hs_cfg.sync_cb = advertise;
    nimble_port_freertos_init(run_host);
}

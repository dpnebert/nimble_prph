
#include "include/gama_nimble_prph_gatt_rollerShade.h"

static const char *TAG = "gama_nimble_prph_gatt_rollerShade";

const ble_uuid128_t uuid_service_payload;
const ble_uuid128_t uuid_characteristic_payload;
const ble_uuid128_t uuid_service_action;
const ble_uuid128_t uuid_characteristic_action;


// UUID Definitions
const ble_uuid128_t uuid_service_payload =
BLE_UUID128_INIT(0x7d, 0x38, 0xca, 0x5e, 0x6c, 0x93, 0x43, 0xa9, 0xa2, 0xdd, 0xb2, 0xa7, 0x17, 0xb6, 0xda, 0x8a);
const ble_uuid128_t uuid_characteristic_payload =
    BLE_UUID128_INIT(0x32, 0x5e, 0xd8, 0x34, 0x68, 0x9c, 0x41, 0x8e, 0x92, 0x44, 0x0e, 0x08, 0xe9, 0x9c, 0x42, 0x36);

const ble_uuid128_t uuid_service_action =
BLE_UUID128_INIT(0x49, 0xcb, 0xf6, 0x30, 0xe0, 0x66, 0x41, 0x68, 0xab, 0x67, 0x9b, 0xe5, 0x56, 0x53, 0x37, 0x10);
const ble_uuid128_t uuid_characteristic_action =
    BLE_UUID128_INIT(0xf9, 0xe6, 0xf3, 0x92, 0x39, 0xac, 0x4e, 0x23, 0x94, 0x06, 0x36, 0x4b, 0x68, 0xfa, 0x7a, 0xfa);

QueueHandle_t rollershade_action_queue = NULL;
QueueHandle_t rollershade_payload_queue = NULL;

uint16_t payload_handle = 0;
uint16_t action_handle = 0;
static uint32_t last_payload = 0; // store latest
static uint8_t last_action = 0; // store latest


// Function Definitions

int access_payload(uint16_t conn_handle, uint16_t attr_handle,
                         struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    ESP_LOGI(TAG, "access_payload>conn_handle=%d", conn_handle);
    uint32_t payload = 0;

    switch (ctxt->op) {

    case BLE_GATT_ACCESS_OP_READ_CHR:
        MODLOG_DFLT(INFO, "access_payload>BLE_GATT_ACCESS_OP_READ_CHR: attr_handle=%d\n", attr_handle);
        os_mbuf_append(ctxt->om, &last_payload, sizeof(last_payload));
        break;


    case BLE_GATT_ACCESS_OP_WRITE_CHR:
        uint16_t received_length = OS_MBUF_PKTLEN(ctxt->om);
        char *received_data = OS_MBUF_DATA(ctxt->om, char*);

        if (received_length == sizeof(uint32_t)) {
            memcpy(&payload, received_data, received_length);

            memcpy(&last_payload, received_data, received_length);

            ESP_LOGI(TAG, "Received 32-bit payload: 0x%08" PRIX32, payload);

            if (rollershade_payload_queue != NULL) {
                if (xQueueSend(rollershade_payload_queue, &payload, pdMS_TO_TICKS(100)) == pdTRUE) {


                    // Create a buffer with the payload
                    struct os_mbuf *om = ble_hs_mbuf_from_flat(&payload, sizeof(payload));
                    if (!om) {
                        ESP_LOGE(TAG, "Failed to allocate mbuf for payload");
                        return ESP_FAIL;
                    }

                    // Send notification with data
                    int rc = ble_gatts_notify_custom(conn_handle, payload_handle, om);
                    if (rc == 0) {
                        ESP_LOGI(TAG, "Notification sent successfully");
                    } else {
                        ESP_LOGE(TAG, "Failed to send notification, rc=%d", rc);
                    }


                    ESP_LOGI(TAG, "Payload queued and notified");
                } else {
                    ESP_LOGE(TAG, "Failed to queue payload - queue full");
                }
            }
        } else {
            ESP_LOGW(TAG, "Invalid payload length: %d bytes", received_length);
        }
    break;

    default:
        return BLE_ATT_ERR_UNLIKELY;

    }
    return 0;
}






int access_action(uint16_t conn_handle, uint16_t attr_handle,
                         struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    switch (ctxt->op) {
    case BLE_GATT_ACCESS_OP_READ_CHR:
        MODLOG_DFLT(INFO, "access_action>Read request for characteristic: attr_handle=%d\n", attr_handle);
        os_mbuf_append(ctxt->om, &last_action, sizeof(last_action));
        break;
    case BLE_GATT_ACCESS_OP_WRITE_CHR:
        MODLOG_DFLT(INFO, "access_action>Write request for characteristic: attr_handle=%d\n", attr_handle);

        uint16_t received_length = OS_MBUF_PKTLEN(ctxt->om);
        char* received_data = OS_MBUF_DATA(ctxt->om, char*);

        // Check if we received exactly 1 bytes (8 bits)
        if (received_length == sizeof(uint8_t)) {
            uint32_t action = 0; // Initialize to 0
            memcpy(&action, received_data, received_length); // Use received_length instead of sizeof


            memcpy(&last_action, received_data, received_length);

            ESP_LOGI(TAG, "Received action: 0x%08" PRIX32, action);

            // Send to queue for RMT processing
            if (rollershade_action_queue != NULL) {
                if(0 == action || 1 == action) {
                    ESP_LOGI(TAG, "Received action: %s", action ? "Open" : "Close");
                    BaseType_t result = xQueueSend(rollershade_action_queue, &action, pdMS_TO_TICKS(100));
                    if (result == pdTRUE) {
                        ESP_LOGI(TAG, "Action queued successfully");



                        
                        // Create a buffer with the action
                        struct os_mbuf *om = ble_hs_mbuf_from_flat(&action, sizeof(action));
                        if (!om) {
                            ESP_LOGE(TAG, "Failed to allocate mbuf for action");
                            return ESP_FAIL;
                        }

                        // Send notification with data
                        int rc = ble_gatts_notify_custom(conn_handle, action_handle, om);
                        if (rc == 0) {
                            ESP_LOGI(TAG, "Notification sent successfully");
                        } else {
                            ESP_LOGE(TAG, "Failed to send notification, rc=%d", rc);
                        }







                    } else {
                        ESP_LOGE(TAG, "Failed to queue action - queue full");
                    }
                } else {
                    ESP_LOGW(TAG, "Invalid action value: 0x%08" PRIX32 " (expected 0 or 1)", action);
                }
            } else {
                ESP_LOGE(TAG, "Queue not initialized");
            }
        } else {
            ESP_LOGW(TAG, "Invalid action length: %d bytes (expected 4)", received_length);
        }
        
        break;
    default:
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}





const struct ble_gatt_svc_def gatt_svr_svcs[] = {
    {
        // Service: Shade Control
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &uuid_service_payload.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                // Characteristic: RX
                .uuid = &uuid_characteristic_payload.u,
                .access_cb = access_payload,
                //.flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY | BLE_GATT_CHR_F_WRITE,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_NOTIFY,

            }, {
                0, // No more characteristics in this service
            },
        },
    },
    {
        // Service: Shade Control
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &uuid_service_action.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                // Characteristic: RX
                .uuid = &uuid_characteristic_action.u,
                .access_cb = access_action,
                //.flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY | BLE_GATT_CHR_F_WRITE,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_NOTIFY,
            }, {
                0, // No more characteristics in this service
            },
        },
    },
    {
        0, // No more services
    },
};


esp_err_t gama_nimble_prph_rollerShade_init(void)
{
    // Initialize the roller shade service and characteristics
    return ESP_OK;
}



void gatt_svr_register_cb(struct ble_gatt_register_ctxt *ctxt, void *arg)
{
    char buf[BLE_UUID_STR_LEN];
    switch (ctxt->op) {
    case BLE_GATT_REGISTER_OP_SVC:
        MODLOG_DFLT(INFO, "Registered service %s with handle=%d\n",
                    ble_uuid_to_str(ctxt->svc.svc_def->uuid, buf), ctxt->svc.handle);
        break;
    case BLE_GATT_REGISTER_OP_CHR:
        MODLOG_DFLT(INFO, "Registered characteristic %s with def_handle=%d val_handle=%d\n",
                    ble_uuid_to_str(ctxt->chr.chr_def->uuid, buf), ctxt->chr.def_handle,
                    ctxt->chr.val_handle);
        if (ble_uuid_cmp(ctxt->chr.chr_def->uuid, &uuid_characteristic_payload.u) == 0) {
            payload_handle = ctxt->chr.val_handle; // store for notify
        }
        if (ble_uuid_cmp(ctxt->chr.chr_def->uuid, &uuid_characteristic_action.u) == 0) {
            action_handle = ctxt->chr.val_handle; // store for notify
        }
        break;
    case BLE_GATT_REGISTER_OP_DSC:
        MODLOG_DFLT(INFO, "Registered descriptor %s with handle=%d\n",
                    ble_uuid_to_str(ctxt->dsc.dsc_def->uuid, buf), ctxt->dsc.handle);
        break;
    default:
        break;
    }
}

int gatt_svr_init(void)
{
    int rc;

    

    // Create queue for 64-bit payloads (capacity of 10 items)
    rollershade_payload_queue = xQueueCreate(10, sizeof(uint32_t));
    if (rollershade_payload_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create rollershade payload queue");
        return -1;
    }
    ESP_LOGI(TAG, "rollershade payload queue created successfully");

    

    // Create queue for 64-bit action (capacity of 10 items)
    rollershade_action_queue = xQueueCreate(10, sizeof(uint32_t));
    if (rollershade_action_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create rollershade action queue");
        return -1;
    }
    ESP_LOGI(TAG, "rollershade action queue created successfully");


    rc = ble_gatts_count_cfg(gatt_svr_svcs);
    if (rc != 0) {
        return rc;
    }

    rc = ble_gatts_add_svcs(gatt_svr_svcs);
    if (rc != 0) {
        return rc;
    }

    return 0;
}
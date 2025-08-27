#ifndef GAMA_NIMBLE_PRPH_GATT_H

#include <stdio.h>
#include "host/ble_gatt.h"
#include "nimble/ble.h"
#include "host/ble_hs.h"
#include "modlog/modlog.h"

#define GATT_SVR_SVC_ALERT_UUID               SVC_ALERT_UUID
#define GATT_SVR_CHR_SUP_NEW_ALERT_CAT_UUID   GATT_SVR_CHR_SUP_NEW_ALERT_CAT_UUID
#define GATT_SVR_CHR_NEW_ALERT                GATT_SVR_CHR_NEW_ALERT
#define GATT_SVR_CHR_SUP_UNR_ALERT_CAT_UUID   GATT_SVR_CHR_SUP_UNR_ALERT_CAT_UUID
#define GATT_SVR_CHR_UNR_ALERT_STAT_UUID      GATT_SVR_CHR_UNR_ALERT_STAT_UUID
#define GATT_SVR_CHR_ALERT_NOT_CTRL_PT        GATT_SVR_CHR_ALERT_NOT_CTRL_PT

void gatt_svr_register_cb(struct ble_gatt_register_ctxt *ctxt, void *arg);
int gatt_svr_init(void);

#endif /* GAMA_NIMBLE_PRPH_GATT_H */
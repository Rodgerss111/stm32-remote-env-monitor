#include "comms_interface.h"
#include "lora_config.h"
#include "LmHandler.h"
#include "power_manager.h"

typedef enum { COMMS_STATE_IDLE, COMMS_STATE_JOINING, COMMS_STATE_TX_PENDING, COMMS_STATE_SLEEP } comms_internal_state_t;
static comms_internal_state_t internal_state = COMMS_STATE_IDLE;
static bool is_joined = false;

static void OnJoinRequest(LmHandlerJoinParams_t *params) {
    if (params->Status == LORAMAC_HANDLER_SUCCESS) {
        is_joined = true;
        internal_state = COMMS_STATE_IDLE;
    } else {
        // Backoff/Retry is handled by the Scheduler's window timeout
        internal_state = COMMS_STATE_IDLE; 
    }
}

static void OnTxData(LmHandlerTxParams_t *params) {
    internal_state = COMMS_STATE_IDLE;
}

/* Hardened Provisioning Check */
static bool Comms_IsProvisioned(void) {
    for (int i = 0; i < 8; i++) if (LORAWAN_DEVICE_EUI[i] != 0) return true;
    return false;
}

comms_status_t Comms_Init(void) {
    if (!Comms_IsProvisioned()) return COMMS_ERR_PARAM;
    
    // Static allocation to prevent dangling pointers from compound literals
    static LmHandlerParams_t lmParams;
    lmParams.Region = ACTIVE_REGION;
    lmParams.AdrEnable = LORAWAN_ADR_STATE;
    lmParams.TxDatarate = LORAWAN_DEFAULT_DATARATE;
    lmParams.PublicNetworkEnable = true;

    if (LmHandlerInit(&LmCallbacks, &lmParams) != LORAMAC_HANDLER_SUCCESS) {
        return COMMS_ERR_RADIO;
    }
    return COMMS_OK;
}

comms_status_t Comms_StartJoin(void) {
    if (is_joined) return COMMS_OK;
    internal_state = COMMS_STATE_JOINING;
    LmHandlerJoin();
    return COMMS_OK;
}

bool Comms_IsBusy(void) {
    return (internal_state == COMMS_STATE_JOINING || internal_state == COMMS_STATE_TX_PENDING);
}

void Comms_Sleep(void) {
    LmHandlerStop(); // Put Mac and Radio (SX126x/SX127x) to Sleep
    internal_state = COMMS_STATE_SLEEP;
}

comms_status_t Comms_SendTelemetry(const uint8_t *data, uint8_t len) {
    if (!is_joined) return COMMS_ERR_NO_NETWORK;
    if (internal_state != COMMS_STATE_IDLE) return COMMS_ERR_BUSY;

    LmHandlerAppData_t appData = { .Buffer = (uint8_t*)data, .BufferSize = len, .Port = LORAWAN_APP_PORT };
    if (LmHandlerSend(&appData, LORAWAN_HANDLER_UNCONFIRMED_MSG) != LORAMAC_HANDLER_SUCCESS) {
        return COMMS_ERR_RADIO;
    }

    internal_state = COMMS_STATE_TX_PENDING;
    return COMMS_OK;
}
#ifndef SOC_STATUS_H
#define SOC_STATUS_H

typedef enum {
    SOC_OK = 0,
    SOC_ERR_ARG = 1,
    SOC_ERR_TIMEOUT = 2,
    SOC_ERR_IO = 3,
    SOC_ERR_BUSY = 4,
    SOC_ERR_STATE = 5
} soc_status_t;

#endif

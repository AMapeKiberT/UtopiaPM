#ifndef UPM_CONFIG_H
#define UPM_CONFIG_H

#include <stdbool.h>

typedef struct {
    bool sandbox;
    bool debug;
} UpmConfig;

void config_load(UpmConfig *cfg);
const UpmConfig *config_get(void);

#endif /* UPM_CONFIG_H */

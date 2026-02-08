#ifndef DOD_SOA_SYSTEM_H
#define DOD_SOA_SYSTEM_H

#include "common.h"

/* Frequently accessed */
typedef struct {
    float* x;
    float* y;
    float* z;
} PositionData;

typedef struct {
    float* vx;
    float* vy;
    float* vz;
} VelocityData;

/* Rarely accessed */
typedef struct {
    int* health;
    int* max_health;
    int* armor;
    int* damage;
} CombatData;

typedef struct {
    char** names;
    EntityId* ids;
    Flags* flags;
} MetaData;

typedef struct {
    PositionData positions;
    VelocityData velocities;
    CombatData combat;
    MetaData meta;
    uint8_t* alive_mask;
    size_t count;
    size_t capacity;
} EntitySystemSoA;

void soa_init(EntitySystemSoA* sys);
void soa_free(EntitySystemSoA* sys);
void soa_populate(EntitySystemSoA* sys, size_t count, unsigned int seed);
void soa_clear(EntitySystemSoA* sys);

void soa_update_positions(EntitySystemSoA* sys, float dt);
void soa_update_positions_interleaved(EntitySystemSoA* sys, float dt);
void soa_update_positions_with_bounds(EntitySystemSoA* sys, float dt, float bound);
void soa_update_alive_entities(EntitySystemSoA* sys, float dt);
void soa_update_alive_entities_partitioned(EntitySystemSoA* sys, float dt, size_t alive_count);
float soa_calculate_total_energy(const EntitySystemSoA* sys);

size_t soa_get_count(const EntitySystemSoA* sys);
size_t soa_get_memory_usage(const EntitySystemSoA* sys);
const char* soa_get_name(void);

#endif /* DOD_SOA_SYSTEM_H */
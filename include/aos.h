#ifndef DOD_AOS_SYSTEM_H
#define DOD_AOS_SYSTEM_H

#include "common.h"

typedef struct {
    /* Frequently accessed */
    float x, y, z;
    float vx, vy, vz;
    
    /* Rarely accessed */
    int health;
    int max_health;
    int armor;
    int damage;
    char name[DOD_NAME_MAX_LEN];
    EntityId id;
    Flags flags;
} EntityAoS;

typedef struct {
    EntityAoS* entities;
    size_t count;
    size_t capacity;
} EntitySystemAoS;

void aos_init(EntitySystemAoS* sys);
void aos_free(EntitySystemAoS* sys);
void aos_populate(EntitySystemAoS* sys, size_t count, unsigned int seed);
void aos_clear(EntitySystemAoS* sys);

void aos_update_positions(EntitySystemAoS* sys, float dt);
void aos_update_positions_with_bounds(EntitySystemAoS* sys, float dt, float bound);
void aos_update_alive_positions(EntitySystemAoS* sys, float dt);
float aos_calculate_total_energy(const EntitySystemAoS* sys);

size_t aos_get_count(const EntitySystemAoS* sys);
size_t aos_get_memory_usage(const EntitySystemAoS* sys);
const char* aos_get_name(void);

#endif /* DOD_AOS_SYSTEM_H */
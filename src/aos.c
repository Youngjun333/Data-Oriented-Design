#include "aos.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Simple random number generator */
static unsigned int g_aos_seed;

/**
 * aos_srand() - Sets the random number seed.
 * @seed: A random number
 *
 * Initializes the random number seed.
 * 
 * NOTE: A custom linear congruential generator is used because C's
 *       rand() is implementation defined.
 */
static void aos_srand(unsigned int seed) {
    g_aos_seed = seed;
}

/**
 * aos_randf() - Generates a random floating point number.
 * @min: Minimum allowed range 
 * @max: Maximum allowed range
 *  
 * Returns a random floating point number. 
 */
static float aos_randf(float min, float max) {
    g_aos_seed = g_aos_seed * 1103515245 + 12345;
    float t = (float)(g_aos_seed & 0x7FFFFFFF) / (float)0x7FFFFFFF;
    return min + t * (max - min);
}

/**
 * aos_randi() - Sets the random number integer number.
 * @min: Minimum allowed range 
 * @max: Maximum allowed range
 * 
 * Returns a random integer number. 
 */
static int aos_randi(int min, int max) {
    g_aos_seed = g_aos_seed * 1103515245 + 12345;
    return min + (int)(g_aos_seed % (unsigned int)(max - min + 1));
}

/**
 * aos_init() - Allocates the entity system
 * @sys: Pointer to the entity system to populate.
 *
 * Resets the field variables.
 */
void aos_init(EntitySystemAoS* sys) {
    sys->entities = NULL;
    sys->count = 0;
    sys->capacity = 0;
}

/**
 * aos_free() - Deallocates the entity system
 * @sys: Pointer to the entity system to populate.
 *
 * Deallocates the entity system and resets the field variables.
 */
void aos_free(EntitySystemAoS* sys) {
    free(sys->entities);
    sys->entities = NULL;
    sys->count = 0;
    sys->capacity = 0;
}

/**
 * aos_populate() - Populate the AoS entity system with random entities.
 * @sys: Pointer to the entity system to populate.
 * @count: Number of entities to generate. Reallocates only if count
 *         exceeds current capacity.
 * @seed: Seed for the deterministic random number generator.
 *
 * Fills the entity system with randomly generated positions, velocities,
 * and combat stats. Uses a linear congruential generator seeded with
 * @seed for reproducible results across benchmark runs.
 */
void aos_populate(EntitySystemAoS* sys, size_t count, unsigned int seed) {
    /* Only reallocate if capacity is insufficient */
    if (count > sys->capacity) {
        free(sys->entities);
        sys->entities = (EntityAoS*)malloc(count * sizeof(EntityAoS));
        if (!sys->entities) {
            fprintf(stderr, "Failed to allocate AoS entities\n");
            sys->count = 0;
            sys->capacity = 0;
            return;
        }
        sys->capacity = count;
    }
    
    sys->count = count;
    
    aos_srand(seed);
    
    for (size_t i = 0; i < count; ++i) {
        EntityAoS* e = &sys->entities[i];
        e->x = aos_randf(-1000.0f, 1000.0f);
        e->y = aos_randf(-1000.0f, 1000.0f);
        e->z = aos_randf(-1000.0f, 1000.0f);
        e->vx = aos_randf(-10.0f, 10.0f);
        e->vy = aos_randf(-10.0f, 10.0f);
        e->vz = aos_randf(-10.0f, 10.0f);
        e->health = aos_randi(1, 100);
        e->max_health = 100;
        e->armor = aos_randi(1, 100);
        e->damage = aos_randi(1, 100);
        snprintf(e->name, DOD_NAME_MAX_LEN, "Entity_%zu", i);
        e->id = i;
        e->flags = 0;
    }
}

/**
 * aos_clear() - Resets the number of entities. 
 * @sys: Pointer to the entity system to populate.
 *
 * Resets the number of entities. 
 */
void aos_clear(EntitySystemAoS* sys) {
    sys->count = 0;
}

/**
 * aos_update_positions() - Updates the position of the entities 
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * 
 * Updates the position of the entities by the difference scalar. 
 */
void aos_update_positions(EntitySystemAoS* sys, float dt) {
    const size_t n = sys->count;
    EntityAoS* entities = sys->entities;
    
    for (size_t i = 0; i < n; ++i) {
        entities[i].x += entities[i].vx * dt;
        entities[i].y += entities[i].vy * dt;
        entities[i].z += entities[i].vz * dt;
    }
}

/**
 * aos_update_positions_with_bounds() - Updates the position of the entities.
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * @bound: Allowed boundary
 * 
 * Updates the position of the entities by the difference scalar.
 * If the updated position is out of bounds, then the new position is set to the bound.
 */
void aos_update_positions_with_bounds(EntitySystemAoS* sys, float dt, float bound) {
    const size_t n = sys->count;
    EntityAoS* entities = sys->entities;
    
    for (size_t i = 0; i < n; ++i) {
        EntityAoS* e = &entities[i];
        
        e->x += e->vx * dt;
        e->y += e->vy * dt;
        e->z += e->vz * dt;
        
        /* Branch-heavy bounds checking */
        if (e->x > bound)  { e->x = bound;  e->vx = -e->vx; }
        if (e->x < -bound) { e->x = -bound; e->vx = -e->vx; }
        if (e->y > bound)  { e->y = bound;  e->vy = -e->vy; }
        if (e->y < -bound) { e->y = -bound; e->vy = -e->vy; }
        if (e->z > bound)  { e->z = bound;  e->vz = -e->vz; }
        if (e->z < -bound) { e->z = -bound; e->vz = -e->vz; }
    }
}

/**
 * aos_update_alive_positions() - Updates the position of the allowed entities.
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * 
 * Updates the position of the entities that are alive by the difference scalar. 
 */
void aos_update_alive_positions(EntitySystemAoS* sys, float dt) {
    const size_t n = sys->count;
    EntityAoS* entities = sys->entities;
    
    for (size_t i = 0; i < n; ++i) {
        if (entities[i].health > 0) {
            entities[i].x += entities[i].vx * dt;
            entities[i].y += entities[i].vy * dt;
            entities[i].z += entities[i].vz * dt;
        }
    }
}

/**
 * aos_calculate_total_energy() - Calculates the total energy of the entities.
 * @sys: Pointer to the entity system to populate.
 * 
 * Calculates the total energy of the entities. 
 */
float aos_calculate_total_energy(const EntitySystemAoS* sys) {
    float total = 0.0f;
    const size_t n = sys->count;
    const EntityAoS* entities = sys->entities;
    
    for (size_t i = 0; i < n; ++i) {
        float speed_sq = entities[i].vx * entities[i].vx +
                         entities[i].vy * entities[i].vy +
                         entities[i].vz * entities[i].vz;
        total += 0.5f * speed_sq;
    }
    
    return total;
}

/**
 * aos_calculate_count() - Returns the number of entities.
 * @sys: Pointer to the entity system to populate.
 * 
 * Returns the number of entities. 
 */
size_t aos_get_count(const EntitySystemAoS* sys) {
    return sys->count;
}

/**
 * aos_get_memory_usage() - Returns how many entities can currently fit in the buffer. 
 * @sys: Pointer to the entity system to populate.
 * 
 * Returns how many entities can currently fit in the buffer.
 */
size_t aos_get_memory_usage(const EntitySystemAoS* sys) {
    return sys->capacity * sizeof(EntityAoS);
}

/**
 * aos_calculate_total_name() - Returns the name of the data layout strategy. 
 * @void: None 
 * 
 * Returns the name of the data layout strategy. 
 */
const char* aos_get_name(void) {
    return "AoS";
}
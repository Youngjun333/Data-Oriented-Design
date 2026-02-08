#include "soa.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Simple random number generator */
static unsigned int g_soa_seed;

/**
 * soa_srand() - Sets the random number seed.
 * @seed: A random number
 *
 * Initializes the random number seed.
 * 
 * NOTE: A custom linear congruential generator is used because C's
 *       rand() is implementation defined.
 */
static void soa_srand(unsigned int seed) {
    g_soa_seed = seed;
}

/**
 * soa_randf() - Generates a random floating point number.
 * @min: Minimum allowed range 
 * @max: Maximum allowed range
 *  
 * Returns a random floating point number. 
 */
static float soa_randf(float min, float max) {
    g_soa_seed = g_soa_seed * 1103515245 + 12345;
    float t = (float)(g_soa_seed & 0x7FFFFFFF) / (float)0x7FFFFFFF;
    return min + t * (max - min);
}

/**
 * soa_randi() - Sets the random number integer number.
 * @min: Minimum allowed range 
 * @max: Maximum allowed range
 * 
 * Returns a random integer number. 
 */
static int soa_randi(int min, int max) {
    g_soa_seed = g_soa_seed * 1103515245 + 12345;
    return min + (int)(g_soa_seed % (unsigned int)(max - min + 1));
}

/**
 * aos_init() - Allocates the entity system
 * @sys: Pointer to the entity system to populate.
 *
 * Resets the field variables.
 */
void soa_init(EntitySystemSoA* sys) {
    memset(sys, 0, sizeof(EntitySystemSoA));
}

/**
 * soa_free() - Deallocates the entity system
 * @sys: Pointer to the entity system to populate.
 *
 * Deallocates the entity system and resets the field variables.
 */
void soa_free(EntitySystemSoA* sys) {
    /* Free position data */
    free(sys->positions.x);
    free(sys->positions.y);
    free(sys->positions.z);
    
    /* Free velocity data */
    free(sys->velocities.vx);
    free(sys->velocities.vy);
    free(sys->velocities.vz);
    
    /* Free combat data */
    free(sys->combat.health);
    free(sys->combat.max_health);
    free(sys->combat.armor);
    free(sys->combat.damage);
    
    /* Free meta data */
    if (sys->meta.names) {
        for (size_t i = 0; i < sys->count; ++i) {
            free(sys->meta.names[i]);
        }
        free(sys->meta.names);
    }
    free(sys->meta.ids);
    free(sys->meta.flags);
    
    /* Free alive mask */
    free(sys->alive_mask);
    
    memset(sys, 0, sizeof(EntitySystemSoA));
}

/**
 * soa_populate() - Populate the SoA entity system with random entities.
 * @sys: Pointer to the entity system to populate.
 * @count: Number of entities to generate. Reallocates only if count
 *         exceeds current capacity.
 * @seed: Seed for the deterministic random number generator.
 *
 * Fills the entity system with randomly generated positions, velocities,
 * and combat stats. Uses a linear congruential generator seeded with
 * @seed for reproducible results across benchmark runs.
 */
void soa_populate(EntitySystemSoA* sys, size_t count, unsigned int seed) {
    /* Only reallocate if capacity is insufficient */
    if (count > sys->capacity) {
        soa_free(sys);
        
        /* Allocate hot data */
        sys->positions.x = (float*)malloc(count * sizeof(float));
        sys->positions.y = (float*)malloc(count * sizeof(float));
        sys->positions.z = (float*)malloc(count * sizeof(float));
        sys->velocities.vx = (float*)malloc(count * sizeof(float));
        sys->velocities.vy = (float*)malloc(count * sizeof(float));
        sys->velocities.vz = (float*)malloc(count * sizeof(float));
        
        /* Allocate cold data */
        sys->combat.health = (int*)malloc(count * sizeof(int));
        sys->combat.max_health = (int*)malloc(count * sizeof(int));
        sys->combat.armor = (int*)malloc(count * sizeof(int));
        sys->combat.damage = (int*)malloc(count * sizeof(int));
        sys->meta.names = (char**)malloc(count * sizeof(char*));
        sys->meta.ids = (EntityId*)malloc(count * sizeof(EntityId));
        sys->meta.flags = (Flags*)malloc(count * sizeof(Flags));
        
        /* Allocate alive mask */
        sys->alive_mask = (uint8_t*)malloc(count * sizeof(uint8_t));
        
        /* Check allocations */
        if (!sys->positions.x || !sys->positions.y || !sys->positions.z ||
            !sys->velocities.vx || !sys->velocities.vy || !sys->velocities.vz ||
            !sys->combat.health || !sys->meta.names || !sys->alive_mask) {
            fprintf(stderr, "Failed to allocate SoA arrays\n");
            soa_free(sys);
            return;
        }
        
        /* Initialize name pointers to NULL */
        for (size_t i = 0; i < count; ++i) {
            sys->meta.names[i] = NULL;
        }
        
        sys->capacity = count;
    }
    
    sys->count = count;
    
    soa_srand(seed);
    
    for (size_t i = 0; i < count; ++i) {
        sys->positions.x[i] = soa_randf(-1000.0f, 1000.0f);
        sys->positions.y[i] = soa_randf(-1000.0f, 1000.0f);
        sys->positions.z[i] = soa_randf(-1000.0f, 1000.0f);
        sys->velocities.vx[i] = soa_randf(-10.0f, 10.0f);
        sys->velocities.vy[i] = soa_randf(-10.0f, 10.0f);
        sys->velocities.vz[i] = soa_randf(-10.0f, 10.0f);
        sys->combat.health[i] = soa_randi(1, 100);
        sys->combat.max_health[i] = 100;
        sys->combat.armor[i] = soa_randi(1, 100);
        sys->combat.damage[i] = soa_randi(1, 100);
        
        /* Reuse existing name buffer or allocate new one */
        if (!sys->meta.names[i]) {
            sys->meta.names[i] = (char*)malloc(DOD_NAME_MAX_LEN);
        }
        snprintf(sys->meta.names[i], DOD_NAME_MAX_LEN, "Entity_%zu", i);
        sys->meta.ids[i] = i;
        sys->meta.flags[i] = 0;
        
        sys->alive_mask[i] = (sys->combat.health[i] > 0) ? 1 : 0;
    }
}

/**
 * soa_clear() - Resets the number of entities. 
 * @sys: Pointer to the entity system to populate.
 *
 * Resets the number of entities. 
 */
void soa_clear(EntitySystemSoA* sys) {
    sys->count = 0;
}

/**
 * soa_update_positions() - Updates the position of the entities 
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * 
 * Updates the position of the entities by the difference scalar. 
 */
void soa_update_positions(EntitySystemSoA* sys, float dt) {
    const size_t n = sys->count;
    float* restrict x = sys->positions.x;
    float* restrict y = sys->positions.y;
    float* restrict z = sys->positions.z;
    const float* restrict vx = sys->velocities.vx;
    const float* restrict vy = sys->velocities.vy;
    const float* restrict vz = sys->velocities.vz;
    
    /* Separate loops for each component - better vectorization */
    for (size_t i = 0; i < n; ++i) {
        x[i] += vx[i] * dt;
    }
    for (size_t i = 0; i < n; ++i) {
        y[i] += vy[i] * dt;
    }
    for (size_t i = 0; i < n; ++i) {
        z[i] += vz[i] * dt;
    }
}

/**
 * soa_update_positions_interleaved() - Updates the position of the entities.
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * @bound: Allowed boundary
 * 
 * Updates the position of the entities by the difference scalar.
 * If the updated position is out of bounds, then the new position is set to the bound.
 */
void soa_update_positions_interleaved(EntitySystemSoA* sys, float dt) {
    const size_t n = sys->count;
    float* x = sys->positions.x;
    float* y = sys->positions.y;
    float* z = sys->positions.z;
    const float* vx = sys->velocities.vx;
    const float* vy = sys->velocities.vy;
    const float* vz = sys->velocities.vz;
    
    /* Interleaved - still better than AoS */
    for (size_t i = 0; i < n; ++i) {
        x[i] += vx[i] * dt;
        y[i] += vy[i] * dt;
        z[i] += vz[i] * dt;
    }
}

/**
 * soa_update_positions_with_bounds() - Updates the position of the entities.
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * @bound: Allowed boundary
 * 
 * Updates the position of the entities by the difference scalar.
 * If the updated position is out of bounds, then the new position is set to the bound.
 */
void soa_update_positions_with_bounds(EntitySystemSoA* sys, float dt, float bound) {
    const size_t n = sys->count;
    float* x = sys->positions.x;
    float* y = sys->positions.y;
    float* z = sys->positions.z;
    float* vx = sys->velocities.vx;
    float* vy = sys->velocities.vy;
    float* vz = sys->velocities.vz;
    
    /* Update positions */
    for (size_t i = 0; i < n; ++i) {
        x[i] += vx[i] * dt;
    }
    for (size_t i = 0; i < n; ++i) {
        y[i] += vy[i] * dt;
    }
    for (size_t i = 0; i < n; ++i) {
        z[i] += vz[i] * dt;
    }
    
    /* Branchless bounds clamping for X */
    for (size_t i = 0; i < n; ++i) {
        float old_x = x[i];
        x[i] = DOD_CLAMP(x[i], -bound, bound);
        vx[i] *= (old_x == x[i]) ? 1.0f : -1.0f;
    }
    
    /* Branchless bounds clamping for Y */
    for (size_t i = 0; i < n; ++i) {
        float old_y = y[i];
        y[i] = DOD_CLAMP(y[i], -bound, bound);
        vy[i] *= (old_y == y[i]) ? 1.0f : -1.0f;
    }
    
    /* Branchless bounds clamping for Z */
    for (size_t i = 0; i < n; ++i) {
        float old_z = z[i];
        z[i] = DOD_CLAMP(z[i], -bound, bound);
        vz[i] *= (old_z == z[i]) ? 1.0f : -1.0f;
    }
}

/**
 * soa_update_alive_entities() - Updates the position of the allowed entities.
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * 
 * Updates the position of the entities that are alive by the difference scalar. 
 */
void soa_update_alive_entities(EntitySystemSoA* sys, float dt) {
    const size_t n = sys->count;
    float* x = sys->positions.x;
    float* y = sys->positions.y;
    float* z = sys->positions.z;
    const float* vx = sys->velocities.vx;
    const float* vy = sys->velocities.vy;
    const float* vz = sys->velocities.vz;
    const uint8_t* alive = sys->alive_mask;
    
    /* Mask-based update - avoids unpredictable branches */
    for (size_t i = 0; i < n; ++i) {
        float mask = (float)alive[i];
        x[i] += vx[i] * dt * mask;
        y[i] += vy[i] * dt * mask;
        z[i] += vz[i] * dt * mask;
    }
}

/**
 * soa_update_entities_partitioned() - Updates the position of the allowed entities.
 * @sys: Pointer to the entity system to populate.
 * @dt:  Difference scalar
 * 
 * Updates the position of the entities that are alive by the difference scalar. 
 */
void soa_update_alive_entities_partitioned(EntitySystemSoA* sys, float dt, size_t alive_count) {
    float* x = sys->positions.x;
    float* y = sys->positions.y;
    float* z = sys->positions.z;
    const float* vx = sys->velocities.vx;
    const float* vy = sys->velocities.vy;
    const float* vz = sys->velocities.vz;
    
    /* Assumes alive entities are partitioned to the front */
    for (size_t i = 0; i < alive_count; ++i) {
        x[i] += vx[i] * dt;
        y[i] += vy[i] * dt;
        z[i] += vz[i] * dt;
    }
}

/**
 * soa_calculate_total_energy() - Calculates the total energy of the entities.
 * @sys: Pointer to the entity system to populate.
 * 
 * Calculates the total energy of the entities. 
 */
float soa_calculate_total_energy(const EntitySystemSoA* sys) {
    float total = 0.0f;
    const size_t n = sys->count;
    const float* vx = sys->velocities.vx;
    const float* vy = sys->velocities.vy;
    const float* vz = sys->velocities.vz;
    
    /* Process each velocity component array separately */
    for (size_t i = 0; i < n; ++i) {
        total += vx[i] * vx[i];
    }
    for (size_t i = 0; i < n; ++i) {
        total += vy[i] * vy[i];
    }
    for (size_t i = 0; i < n; ++i) {
        total += vz[i] * vz[i];
    }
    
    return 0.5f * total;
}

/**
 * soa_calculate_count() - Returns the number of entities.
 * @sys: Pointer to the entity system to populate.
 * 
 * Returns the number of entities. 
 */
size_t soa_get_count(const EntitySystemSoA* sys) {
    return sys->count;
}

/**
 * soa_get_memory_usage() - Returns how many entities can currently fit in the buffer. 
 * @sys: Pointer to the entity system to populate.
 * 
 * Returns how many entities can currently fit in the buffer.
 */
size_t soa_get_memory_usage(const EntitySystemSoA* sys) {
    size_t total = 0;
    
    /* Hot data */
    total += sys->capacity * sizeof(float) * 6;  /* positions + velocities */
    
    /* Cold data */
    total += sys->capacity * sizeof(int) * 4;    /* combat stats */
    total += sys->capacity * sizeof(EntityId);
    total += sys->capacity * sizeof(Flags);
    total += sys->capacity * sizeof(uint8_t);    /* alive mask */
    total += sys->capacity * DOD_NAME_MAX_LEN;   /* names (approximate) */
    
    return total;
}

/**
 * soa_calculate_total_name() - Returns the name of the data layout strategy. 
 * @void: None 
 * 
 * Returns the name of the data layout strategy. 
 */
const char* soa_get_name(void) {
    return "SoA";
}
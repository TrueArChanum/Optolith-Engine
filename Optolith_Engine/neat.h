
//  neat.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef NEAT_H
#define NEAT_H

#include <stdbool.h>
#include "math_utils.h"

#define NEAT_SAVE_PATH "best_wurm.txt" // | nodes | connections | inputs | outputs | fitness |

enum {  WURM_NEAT_INPUTS     =   21,     // 12 existing + 3x3 local vision
        WURM_NEAT_OUTPUTS    =    3,     // left, straight, right

        NEAT_MAX_NODES       =  256,
        NEAT_MAX_CONNECTIONS = 1024,

        NEAT_POP_SIZE        =   80,
        NEAT_MAX_SPECIES     =   24  };

typedef enum {
    NEAT_NODE_INPUT,
    NEAT_NODE_HIDDEN,
    NEAT_NODE_OUTPUT,
    NEAT_NODE_BIAS
} NEATNodeType;

typedef struct {
    int id;
    NEATNodeType type;
    float value;
} NEATNode;

typedef struct {
    int in_node;
    int out_node;
    float weight;
    bool enabled;
    int innovation;
} NEATConnection;

typedef struct {
    NEATNode nodes[NEAT_MAX_NODES];
    int node_count;

    NEATConnection conns[NEAT_MAX_CONNECTIONS];
    int conn_count;

    float fitness;
    bool evaluated;

    int input_count;
    int output_count;
} NEATGenome;

typedef struct {
    NEATGenome genome;
    int forward_order[NEAT_MAX_NODES];
    int forward_count;
} NEATNetwork;

typedef struct {
    NEATGenome genomes[NEAT_POP_SIZE];
    float fitness_sum;
    int size;
} NEATSpecies;

typedef struct {
    NEATGenome population[NEAT_POP_SIZE];
    NEATSpecies species[NEAT_MAX_SPECIES];
    int species_count;
    int generation;

    int input_count;
    int output_count;
} NEATPopulation;

// Globals
extern NEATNetwork g_neat_network;
extern NEATNetwork* neat_best_network;
extern NEATPopulation g_pop;

extern bool neat_cancel_requested;
extern int  current_genome;
extern float g_global_best_fitness;

extern RNG neat_rng;

// API
void neat_population_init(NEATPopulation* pop, int input_count, int output_count);
void neat_population_evolve(NEATPopulation* pop);

void neat_init_genome_basic(NEATGenome* g, int input_count, int output_count);
void neat_build_network(NEATNetwork* net, const NEATGenome* g);
void neat_evaluate(NEATNetwork* net, const float* inputs, float* outputs);

void neat_mutate(NEATGenome* g);
void neat_crossover(const NEATGenome* a, const NEATGenome* b, NEATGenome* child);
float neat_distance(const NEATGenome* a, const NEATGenome* b);

// Save/load
bool neat_save_best(const char* path);
bool neat_load_best(const char* path);
bool neat_save_genome(const NEATGenome* g, const char* path);
bool neat_load_genome(NEATGenome* g, const char* path);
bool neat_load_best_into(const char* path, NEATGenome* out);

#endif // NEAT_H


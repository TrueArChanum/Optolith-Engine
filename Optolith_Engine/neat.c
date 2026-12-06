
//  neat.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "neat.h"
#include "math_utils.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

RNG neat_rng;
bool neat_cancel_requested = false;
int  current_genome = 0;
// Global best fitness across all generations
float g_global_best_fitness = -1e9f;   // or -FLT_MAX if you prefer

// Global innovation counter
static int g_next_innovation = 0;
// Simple NEAT config
static const float MUTATE_WEIGHT_PROB     = 0.8f;
static const float MUTATE_ADD_CONN_PROB   = 0.05f;
static const float MUTATE_ADD_NODE_PROB   = 0.03f;
static const float WEIGHT_PERTURB_STDDEV  = 0.5f;
// Speciation coefficients
static const float C1_DISJOINT    = 1.0f;
static const float C2_EXCESS      = 1.0f;
static const float C3_WEIGHT_DIFF = 0.4f;
static const float SPECIES_THRESH = 3.0f;

NEATNetwork g_neat_network;
NEATNetwork* neat_best_network = NULL;
NEATPopulation g_pop;

static int cmp_conn_innov(const void* A, const void* B) {
    const NEATConnection* a = (const NEATConnection*)A;
    const NEATConnection* b = (const NEATConnection*)B;
    return (a->innovation - b->innovation);
}

static bool neat_has_connection(const NEATGenome* g, int in_id, int out_id) {
    for (int i = 0; i < g->conn_count; ++i) {
        if (g->conns[i].in_node == in_id &&
            g->conns[i].out_node == out_id) {
            return true;
            }
    }
    return false;
}

static inline float neat_rand_unit(void) {
    return rng_next(&neat_rng) / 4294967296.0f; // [0,1)
}

static float neat_randf(float min, float max) {
    float r = neat_rand_unit();
    return min + r * (max - min);
}

static void neat_mutate_weights(NEATGenome* g) {
    for (int i = 0; i < g->conn_count; ++i) {
        if (neat_rand_unit() < MUTATE_WEIGHT_PROB)
        {
            float delta = neat_randf(-WEIGHT_PERTURB_STDDEV, WEIGHT_PERTURB_STDDEV);
            g->conns[i].weight += delta;
        }
    }
}

static void neat_mutate_add_connection(NEATGenome* g) {
    if (g->conn_count >= NEAT_MAX_CONNECTIONS) return;

    int tries = 20;
    while (tries-- > 0) {
        int a = rng_range(&neat_rng, g->node_count);
        int b = rng_range(&neat_rng, g->node_count);

        if (a == b) continue;

        NEATNodeType tb = g->nodes[b].type;
        if (tb == NEAT_NODE_INPUT || tb == NEAT_NODE_BIAS)
            continue;

        int in_id  = g->nodes[a].id;
        int out_id = g->nodes[b].id;

        if (neat_has_connection(g, in_id, out_id))
            continue;

        NEATConnection* c = &g->conns[g->conn_count++];
        c->in_node   = in_id;
        c->out_node  = out_id;
        c->weight    = neat_randf(-1.0f, 1.0f);
        c->enabled   = true;
        c->innovation = g_next_innovation++;
        return;
    }
}

static void neat_mutate_add_node(NEATGenome* g) {
    if (g->conn_count == 0) return;
    if (g->node_count >= NEAT_MAX_NODES) return;

    int idx = -1;
    for (int tries = 0; tries < 20; ++tries) {
        int cidx = rng_range(&neat_rng, g->conn_count);

        if (g->conns[cidx].enabled) {
            idx = cidx;
            break;
        }
    }
    if (idx < 0) return;

    NEATConnection* old = &g->conns[idx];
    old->enabled = false;

    int new_id = 0;
    for (int i = 0; i < g->node_count; ++i)
        if (g->nodes[i].id >= new_id) new_id = g->nodes[i].id + 1;

    NEATNode* nn = &g->nodes[g->node_count++];
    nn->id    = new_id;
    nn->type  = NEAT_NODE_HIDDEN;
    nn->value = 0.0f;

    if (g->conn_count + 2 <= NEAT_MAX_CONNECTIONS) {
        NEATConnection* c1 = &g->conns[g->conn_count++];
        c1->in_node   = old->in_node;
        c1->out_node  = new_id;
        c1->weight    = 1.0f;
        c1->enabled   = true;
        c1->innovation = g_next_innovation++;

        NEATConnection* c2 = &g->conns[g->conn_count++];
        c2->in_node   = new_id;
        c2->out_node  = old->out_node;
        c2->weight    = old->weight;
        c2->enabled   = true;
        c2->innovation = g_next_innovation++;
    }
}

void neat_mutate(NEATGenome* g) {
    neat_mutate_weights(g);

    float r = neat_rand_unit();
    if (r < MUTATE_ADD_CONN_PROB) {
        neat_mutate_add_connection(g);
    }

    r = neat_rand_unit();
    if (r < MUTATE_ADD_NODE_PROB) {
        neat_mutate_add_node(g);
    }

    g->evaluated = false;
}

float neat_distance(const NEATGenome* a, const NEATGenome* b) {
    NEATConnection ac[NEAT_MAX_CONNECTIONS];
    NEATConnection bc[NEAT_MAX_CONNECTIONS];
    memcpy(ac, a->conns, a->conn_count * sizeof(NEATConnection));
    memcpy(bc, b->conns, b->conn_count * sizeof(NEATConnection));
    qsort(ac, a->conn_count, sizeof(NEATConnection), cmp_conn_innov);
    qsort(bc, b->conn_count, sizeof(NEATConnection), cmp_conn_innov);

    int i = 0, j = 0;
    int disjoint = 0, excess = 0, matches = 0;
    float weight_diff_sum = 0.0f;

    int n1 = a->conn_count;
    int n2 = b->conn_count;
    int max_innov1 = (n1 > 0) ? ac[n1-1].innovation : 0;
    int max_innov2 = (n2 > 0) ? bc[n2-1].innovation : 0;

    while (i < n1 && j < n2) {
        if (ac[i].innovation == bc[j].innovation) {
            matches++;
            weight_diff_sum += fabsf(ac[i].weight - bc[j].weight);
            i++; j++;
        } else if (ac[i].innovation < bc[j].innovation) {
            if (ac[i].innovation < max_innov2) disjoint++;
            else excess++;
            i++;
        } else {
            if (bc[j].innovation < max_innov1) disjoint++;
            else excess++;
            j++;
        }
    }
    while (i < n1) {
        if (ac[i].innovation < max_innov2) disjoint++;
        else excess++;
        i++;
    }
    while (j < n2) {
        if (bc[j].innovation < max_innov1) disjoint++;
        else excess++;
        j++;
    }

    float W = (matches > 0) ? (weight_diff_sum / matches) : 0.0f;
    float N = (float)((n1 > n2) ? n1 : n2);
    if (N < 1.0f) N = 1.0f;

    return (C1_DISJOINT * disjoint / N) +
    (C2_EXCESS   * excess   / N) +
    (C3_WEIGHT_DIFF * W);
}

void neat_crossover(const NEATGenome* A, const NEATGenome* B, NEATGenome* child) {
    const NEATGenome* a = A;
    const NEATGenome* b = B;

    *child = *a;
    child->fitness = 0.0f;
    child->evaluated = false;

    NEATConnection ac[NEAT_MAX_CONNECTIONS];
    NEATConnection bc[NEAT_MAX_CONNECTIONS];
    memcpy(ac, a->conns, a->conn_count * sizeof(NEATConnection));
    memcpy(bc, b->conns, b->conn_count * sizeof(NEATConnection));
    qsort(ac, a->conn_count, sizeof(NEATConnection), cmp_conn_innov);
    qsort(bc, b->conn_count, sizeof(NEATConnection), cmp_conn_innov);

    child->conn_count = 0;

    int i = 0, j = 0;
    while (i < a->conn_count || j < b->conn_count) {
        if (i < a->conn_count && (j >= b->conn_count || ac[i].innovation < bc[j].innovation)) {
            child->conns[child->conn_count++] = ac[i++];
        } else if (j < b->conn_count && (i >= a->conn_count || bc[j].innovation < ac[i].innovation)) {
            j++;
        } else {
            NEATConnection chosen = (rng_next(&neat_rng) & 1) ? ac[i] : bc[j];

            child->conns[child->conn_count++] = chosen;
            i++; j++;
        }
    }
}

void neat_init_genome_basic(NEATGenome* g, int input_count, int output_count) {
    memset(g, 0, sizeof(*g));

    g->input_count  = input_count;
    g->output_count = output_count;

    int node_id = 0;

    g->nodes[g->node_count].id   = node_id++;
    g->nodes[g->node_count].type = NEAT_NODE_BIAS;
    g->node_count++;

    for (int i = 0; i < input_count; ++i) {
        g->nodes[g->node_count].id   = node_id++;
        g->nodes[g->node_count].type = NEAT_NODE_INPUT;
        g->node_count++;
    }

    for (int i = 0; i < output_count; ++i) {
        g->nodes[g->node_count].id   = node_id++;
        g->nodes[g->node_count].type = NEAT_NODE_OUTPUT;
        g->node_count++;
    }

    for (int i = 0; i < g->node_count; ++i) {
        NEATNodeType t = g->nodes[i].type;
        if (t != NEAT_NODE_INPUT && t != NEAT_NODE_BIAS)
            continue;

        for (int j = 0; j < g->node_count; ++j) {
            if (g->nodes[j].type != NEAT_NODE_OUTPUT)
                continue;

            if (g->conn_count >= NEAT_MAX_CONNECTIONS)
                break;

            NEATConnection* c = &g->conns[g->conn_count++];
            c->in_node   = g->nodes[i].id;
            c->out_node  = g->nodes[j].id;
            c->weight    = neat_randf(-1.0f, 1.0f);
            c->enabled   = true;
            c->innovation = g_next_innovation++;
        }
    }

    g->fitness   = 0.0f;
    g->evaluated = false;
}

void neat_population_init(NEATPopulation* pop, int input_count, int output_count) {
    memset(pop, 0, sizeof(*pop));
    pop->input_count  = input_count;
    pop->output_count = output_count;
    pop->generation   = 0;

    for (int i = 0; i < NEAT_POP_SIZE; ++i)
        neat_init_genome_basic(&pop->population[i], input_count, output_count);

    g_global_best_fitness = -1e30f;
    neat_best_network = NULL;
}

static void neat_clear_species(NEATPopulation* pop) {
    for (int i = 0; i < NEAT_MAX_SPECIES; ++i) {
        pop->species[i].size = 0;
        pop->species[i].fitness_sum = 0.0f;
    }
    pop->species_count = 0;
}

static void neat_add_to_species(NEATPopulation* pop, NEATGenome* g) {
    for (int s = 0; s < pop->species_count; ++s) {
        NEATSpecies* sp = &pop->species[s];
        if (sp->size == 0) continue;

        float d = neat_distance(&sp->genomes[0], g);
        if (d < SPECIES_THRESH) {
            sp->genomes[sp->size++] = *g;
            sp->fitness_sum += g->fitness;
            return;
        }
    }
    if (pop->species_count < NEAT_MAX_SPECIES) {
        NEATSpecies* sp = &pop->species[pop->species_count++];
        sp->size = 0;
        sp->fitness_sum = 0.0f;
        sp->genomes[sp->size++] = *g;
        sp->fitness_sum += g->fitness;
    }
}

static int neat_find_node_index(const NEATGenome* g, int id) {
    for (int i = 0; i < g->node_count; ++i) {
        if (g->nodes[i].id == id) return i;
    }
    return -1;
}

static float neat_sigmoid(float x) {
    return 1.0f / (1.0f + expf(-4.9f * x));
}

void neat_build_network(NEATNetwork* net, const NEATGenome* g) {
    memset(net, 0, sizeof(*net));
    net->genome = *g;

    bool used[NEAT_MAX_NODES] = {0};

    // Mark output nodes
    for (int i = 0; i < g->node_count; ++i) {
        if (g->nodes[i].type == NEAT_NODE_OUTPUT)
            used[i] = true;
    }

    // Backward reachability
    bool changed = true;
    while (changed) {
        changed = false;

        for (int ci = 0; ci < g->conn_count; ++ci) {
            const NEATConnection* c = &g->conns[ci];
            if (!c->enabled) continue;

            int out_idx = neat_find_node_index(g, c->out_node);
            int in_idx  = neat_find_node_index(g, c->in_node);

            if (out_idx < 0 || in_idx < 0) continue;

            if (used[out_idx] && !used[in_idx]) {
                used[in_idx] = true;
                changed = true;
            }
        }
    }

    // Collect reachable nodes
    int order[NEAT_MAX_NODES];
    int count = 0;

    for (int i = 0; i < g->node_count; ++i)
        if (used[i])
            order[count++] = i;

    // Sort by node.id
    for (int i = 0; i < count - 1; ++i) {
        for (int j = i + 1; j < count; ++j) {
            int a = order[i];
            int b = order[j];
            if (g->nodes[a].id > g->nodes[b].id) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    // Store forward order
    net->forward_count = count;
    for (int i = 0; i < count; ++i)
        net->forward_order[i] = order[i];
}

void neat_evaluate(NEATNetwork* net, const float* inputs, float* outputs) {
    NEATGenome* g = &net->genome;

    for (int i = 0; i < g->node_count; ++i) {
        g->nodes[i].value = 0.0f;
    }

    int input_idx = 0;
    for (int i = 0; i < g->node_count; ++i) {
        NEATNode* n = &g->nodes[i];
        if (n->type == NEAT_NODE_BIAS) {
            n->value = 1.0f;
        } else if (n->type == NEAT_NODE_INPUT) {
            n->value = inputs[input_idx++];
        }
    }

    for (int oi = 0; oi < net->forward_count; ++oi) {
        int ni = net->forward_order[oi];
        NEATNode* node = &g->nodes[ni];

        if (node->type == NEAT_NODE_INPUT || node->type == NEAT_NODE_BIAS)
            continue;

        float sum = 0.0f;
        for (int ci = 0; ci < g->conn_count; ++ci) {
            NEATConnection* c = &g->conns[ci];
            if (!c->enabled) continue;
            if (c->out_node != node->id) continue;

            int in_index = neat_find_node_index(g, c->in_node);
            if (in_index < 0) continue;

            sum += g->nodes[in_index].value * c->weight;
        }

        node->value = neat_sigmoid(sum);
    }

    int out_idx = 0;
    for (int i = 0; i < g->node_count; ++i) {
        if (g->nodes[i].type == NEAT_NODE_OUTPUT) {
            outputs[out_idx++] = g->nodes[i].value;
        }
    }
}

bool neat_save_genome(const NEATGenome* g, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return false;

    // Header: structure + fitness
    fprintf(f, "%d %d %d %d %f\n",
            g->node_count,
            g->conn_count,
            g->input_count,
            g->output_count,
            (double)g->fitness);

    // Nodes
    for (int i = 0; i < g->node_count; ++i) {
        fprintf(f, "N %d %d\n",
                g->nodes[i].id,
                (int)g->nodes[i].type);
    }

    // Connections
    for (int i = 0; i < g->conn_count; ++i) {
        const NEATConnection* c = &g->conns[i];
        fprintf(f, "C %d %d %f %d %d\n",
                c->in_node,
                c->out_node,
                (double)c->weight,
                c->enabled ? 1 : 0,
                c->innovation);
    }

    fclose(f);
    return true;
}

bool neat_load_genome(NEATGenome* g, const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return false;

    memset(g, 0, sizeof(*g));

    int node_count, conn_count, input_count, output_count;
    float fitness;

    // Header: structure + fitness
    if (fscanf(f, "%d %d %d %d %f\n",
        &node_count,
        &conn_count,
        &input_count,
        &output_count,
        &fitness) != 5) {
        fclose(f);
    return false;
        }

        if (node_count < 1 || node_count > NEAT_MAX_NODES) {
            fclose(f);
            return false;
        }
        if (conn_count < 0 || conn_count > NEAT_MAX_CONNECTIONS) {
            fclose(f);
            return false;
        }
        if (input_count < 0 || input_count > node_count) {
            fclose(f);
            return false;
        }
        if (output_count < 0 || output_count > node_count) {
            fclose(f);
            return false;
        }

        g->node_count   = node_count;
        g->conn_count   = conn_count;
        g->input_count  = input_count;
        g->output_count = output_count;
        g->fitness      = fitness;

        // Nodes
        for (int i = 0; i < node_count; ++i) {
            int id, t;
            if (fscanf(f, "N %d %d\n", &id, &t) != 2) {
                fclose(f);
                return false;
            }
            g->nodes[i].id    = id;
            g->nodes[i].type  = (NEATNodeType)t;
            g->nodes[i].value = 0.0f;
        }

        // Connections
        for (int i = 0; i < conn_count; ++i) {
            int in_id, out_id, en, innov;
            float w;
            if (fscanf(f, "C %d %d %f %d %d\n",
                &in_id, &out_id, &w, &en, &innov) != 5) {
                fclose(f);
            return false;
                }
                g->conns[i].in_node    = in_id;
                g->conns[i].out_node   = out_id;
                g->conns[i].weight     = w;
                g->conns[i].enabled    = (en != 0);
                g->conns[i].innovation = innov;
        }

        int max_innov = 0;
        for (int i = 0; i < g->conn_count; ++i) {
            if (g->conns[i].innovation > max_innov)
                max_innov = g->conns[i].innovation;
        }
        g_next_innovation = max_innov + 1;

        fclose(f);
        return true;
}

bool neat_save_best(const char* path) {
    if (!neat_best_network)
        return false;
    return neat_save_genome(&neat_best_network->genome, path);
}

// NOTE For playback only (kept for convenience)
bool neat_load_best(const char* path) {
    NEATGenome g;
    if (!neat_load_genome(&g, path))
        return false;

    neat_build_network(&g_neat_network, &g);
    neat_best_network = &g_neat_network;
    return true;
}

// For training + playback (loads into caller + updates globals)
bool neat_load_best_into(const char* path, NEATGenome* out) {
    if (!neat_load_genome(out, path))
        return false;

    neat_build_network(&g_neat_network, out);
    neat_best_network = &g_neat_network;
    return true;
}

void neat_population_evolve(NEATPopulation* pop) {
    neat_clear_species(pop);
    for (int i = 0; i < NEAT_POP_SIZE; ++i)
        neat_add_to_species(pop, &pop->population[i]);

    // best of THIS generation
    NEATGenome* best = &pop->population[0];
    for (int i = 1; i < NEAT_POP_SIZE; ++i) {
        if (pop->population[i].fitness > best->fitness)
            best = &pop->population[i];
    }

    // update global best if improved
    if (best->fitness > g_global_best_fitness) {
        g_global_best_fitness = best->fitness;

        neat_build_network(&g_neat_network, best);
        neat_best_network = &g_neat_network;

        if (!neat_save_best(NEAT_SAVE_PATH)) {
            printf("WARNING: neat_save_best failed!\n");
        } else {
            printf("Saved best_wurm.txt (fitness=%.2f)\n", (double)best->fitness);
        }
    }

    // create new population
    NEATGenome new_pop[NEAT_POP_SIZE];
    new_pop[0] = *best; // elitism

    for (int i = 1; i < NEAT_POP_SIZE; ++i) {
        NEATSpecies* sp = &pop->species[rng_range(&neat_rng, pop->species_count)];
        NEATGenome* p1 = &sp->genomes[rng_range(&neat_rng, sp->size)];
        NEATGenome* p2 = &sp->genomes[rng_range(&neat_rng, sp->size)];

        NEATGenome child;
        if (p1->fitness >= p2->fitness)
            neat_crossover(p1, p2, &child);
        else
            neat_crossover(p2, p1, &child);

        neat_mutate(&child);
        new_pop[i] = child;
    }

    for (int i = 0; i < NEAT_POP_SIZE; ++i)
        pop->population[i] = new_pop[i];

    pop->generation++;
}


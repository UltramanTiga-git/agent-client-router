#ifndef AR_INTERNAL_H
#define AR_INTERNAL_H

#include "agent_router.h"

#define AR_MAX_UNIQUE_SKILLS 256
#define AR_PREFER_BONUS      0.10f

/* ── Router (opaque to callers) ──────────────────── */

struct ArRouter {
    ArAgent       agents[AR_MAX_AGENTS];
    int           agent_count;
    ArConfig      config;
    ArDecomposeFn decompose_fn;
    void         *decompose_ctx;
};

/* ── registry.c ──────────────────────────────────── */

int ar_collect_skills(const ArRouter *router,
                      char out[][AR_MAX_SKILL_LEN], int max_out);

/* ── decomposer.c ────────────────────────────────── */

int ar_decompose_default(const char *task,
                         const char **skills, int skill_count,
                         ArSubTask *out, int max_out);

/* ── matcher.c ───────────────────────────────────── */

typedef struct {
    int   agent_idx;
    float match_ratio;
} ArMatch;

int ar_find_candidates(const ArAgent *agents, int agent_count,
                       const ArSubTask *task,
                       ArMatch *out, int max_out);

/* ── ranker.c ────────────────────────────────────── */

float ar_score(const ArConfig *cfg, const ArAgent *agent, float match_ratio);

#endif /* AR_INTERNAL_H */

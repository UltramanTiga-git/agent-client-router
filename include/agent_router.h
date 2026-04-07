/*
 * agent-router-mobile — On-device agent routing engine
 *
 * Pure C library for skill-aware agent routing on Android and iOS.
 * No network required. Single malloc. ~130 KB memory footprint.
 */
#ifndef AGENT_ROUTER_H
#define AGENT_ROUTER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── Capacity limits (tune per use-case) ─────────── */

#define AR_MAX_AGENTS        128
#define AR_MAX_SKILLS         16
#define AR_MAX_SUBTASKS       16
#define AR_MAX_CANDIDATES     32
#define AR_MAX_ID_LEN         64
#define AR_MAX_NAME_LEN      128
#define AR_MAX_SKILL_LEN      48
#define AR_MAX_DESC_LEN      256

/* ── Agent ───────────────────────────────────────── */

typedef struct {
    char  id[AR_MAX_ID_LEN];
    char  name[AR_MAX_NAME_LEN];
    char  skills[AR_MAX_SKILLS][AR_MAX_SKILL_LEN];
    int   skill_count;
    float success_rate;   /* 0.0 – 1.0 */
    float latency;        /* 0.0 – 1.0, lower = faster  */
    float cost;           /* 0.0 – 1.0, lower = cheaper */
} ArAgent;

/* ── Sub-task ────────────────────────────────────── */

typedef struct {
    char description[AR_MAX_DESC_LEN];
    char required_skills[AR_MAX_SKILLS][AR_MAX_SKILL_LEN];
    int  skill_count;
} ArSubTask;

/* ── Plan output ─────────────────────────────────── */

typedef struct {
    char  agent_id[AR_MAX_ID_LEN];
    float score;
} ArScoreEntry;

typedef struct {
    ArSubTask    task;
    char         agent_id[AR_MAX_ID_LEN];
    char         agent_name[AR_MAX_NAME_LEN];
    float        score;
    int          candidate_count;
    ArScoreEntry candidates[AR_MAX_CANDIDATES];  /* populated when debug=1 */
} ArPlanStep;

typedef struct {
    ArPlanStep steps[AR_MAX_SUBTASKS];
    int        step_count;
} ArPlan;

/* ── Ranking weights ─────────────────────────────── */

typedef struct {
    float w_skill_match;    /* default:  0.60 */
    float w_success_rate;   /* default:  0.30 */
    float w_latency;        /* default: -0.05 */
    float w_cost;           /* default: -0.05 */
} ArConfig;

ArConfig ar_default_config(void);

/* ── Plan request ────────────────────────────────── */

typedef struct {
    const char *keyword;    /* substring matched against sub-task description */
    const char *agent_id;
} ArForceAssign;

typedef struct {
    const char           *task;
    const ArForceAssign  *force_assigns;
    int                   force_count;
    const char *const    *preferred_ids;
    int                   preferred_count;
    const char           *default_agent_id;
    int                   debug_scores;
} ArPlanRequest;

/* ── Custom decomposer hook ──────────────────────── */
/*
 * Plug in an on-device LLM (e.g. OpenCLAW) to replace the built-in
 * rule-based decomposer. Return the number of sub-tasks written, or
 * negative on error.
 */
typedef int (*ArDecomposeFn)(
    const char  *task,
    const char **available_skills,
    int          skill_count,
    ArSubTask   *out_tasks,
    int          max_tasks,
    void        *user_data
);

/* ── Router lifecycle ────────────────────────────── */

typedef struct ArRouter ArRouter;

ArRouter *ar_router_create(const ArConfig *config);   /* NULL → defaults */
void      ar_router_destroy(ArRouter *router);

/* ── Agent management ────────────────────────────── */

int            ar_register(ArRouter *router, const ArAgent *agent);
int            ar_agent_count(const ArRouter *router);
const ArAgent *ar_get_agent(const ArRouter *router, const char *id);

/* ── Decomposer ──────────────────────────────────── */

void ar_set_decomposer(ArRouter *router, ArDecomposeFn fn, void *user_data);

/* ── Planning ────────────────────────────────────── */

int ar_plan(ArRouter *router, const ArPlanRequest *req, ArPlan *out);

/* ── JSON plugin loader (optional convenience) ───── */

int ar_load_json(ArRouter *router, const char *json_str);

#ifdef __cplusplus
}
#endif

#endif /* AGENT_ROUTER_H */

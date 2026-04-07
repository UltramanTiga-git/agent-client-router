#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ── Lifecycle ───────────────────────────────────── */

ArRouter *ar_router_create(const ArConfig *config)
{
    ArRouter *r = (ArRouter *)calloc(1, sizeof(ArRouter));
    if (!r) return NULL;
    r->config = config ? *config : ar_default_config();
    return r;
}

void ar_router_destroy(ArRouter *r) { free(r); }

void ar_set_decomposer(ArRouter *r, ArDecomposeFn fn, void *ctx)
{
    if (!r) return;
    r->decompose_fn  = fn;
    r->decompose_ctx = ctx;
}

/* ── Core planning pipeline ──────────────────────── */

int ar_plan(ArRouter *r, const ArPlanRequest *req, ArPlan *out)
{
    if (!r || !req || !req->task || !out) return -1;
    memset(out, 0, sizeof(ArPlan));

    /* 1. Collect every unique skill from the registry */
    char skill_buf[AR_MAX_UNIQUE_SKILLS][AR_MAX_SKILL_LEN];
    int  skill_n = ar_collect_skills(r, skill_buf, AR_MAX_UNIQUE_SKILLS);

    const char *skill_ptrs[AR_MAX_UNIQUE_SKILLS];
    for (int i = 0; i < skill_n; i++)
        skill_ptrs[i] = skill_buf[i];

    /* 2. Decompose (custom callback or built-in rules) */
    ArSubTask subs[AR_MAX_SUBTASKS];
    int sub_n;

    if (r->decompose_fn)
        sub_n = r->decompose_fn(req->task, skill_ptrs, skill_n,
                                subs, AR_MAX_SUBTASKS, r->decompose_ctx);
    else
        sub_n = ar_decompose_default(req->task, skill_ptrs, skill_n,
                                     subs, AR_MAX_SUBTASKS);
    if (sub_n <= 0) return -1;

    /* 3. For each sub-task: match → rank → assign */
    for (int i = 0; i < sub_n; i++) {
        ArPlanStep *step = &out->steps[out->step_count];
        step->task = subs[i];

        /* 3a. Force assignment */
        int forced = 0;
        if (req->force_assigns) {
            for (int f = 0; f < req->force_count; f++) {
                if (req->force_assigns[f].keyword &&
                    strstr(subs[i].description,
                           req->force_assigns[f].keyword)) {
                    const ArAgent *fa =
                        ar_get_agent(r, req->force_assigns[f].agent_id);
                    if (fa) {
                        snprintf(step->agent_id, AR_MAX_ID_LEN, "%s", fa->id);
                        snprintf(step->agent_name, AR_MAX_NAME_LEN,
                                 "%s", fa->name);
                        step->score = 1.0f;
                        step->candidate_count = 1;
                        forced = 1;
                        break;
                    }
                }
            }
        }

        if (!forced) {
            /* 3b. Match: find agents whose skills overlap */
            ArMatch matches[AR_MAX_AGENTS];
            int m_n = ar_find_candidates(r->agents, r->agent_count,
                                         &subs[i], matches, AR_MAX_AGENTS);

            float best   = -1.0f;
            int   best_i = -1;
            step->candidate_count = m_n;

            for (int m = 0; m < m_n; m++) {
                const ArAgent *a = &r->agents[matches[m].agent_idx];
                float s = ar_score(&r->config, a, matches[m].match_ratio);

                /* Boost preferred agents */
                if (req->preferred_ids) {
                    for (int p = 0; p < req->preferred_count; p++) {
                        if (strcmp(a->id, req->preferred_ids[p]) == 0) {
                            s += AR_PREFER_BONUS;
                            break;
                        }
                    }
                }

                /* Debug: record candidate scores */
                if (req->debug_scores && m < AR_MAX_CANDIDATES) {
                    snprintf(step->candidates[m].agent_id,
                             AR_MAX_ID_LEN, "%s", a->id);
                    step->candidates[m].score = s;
                }

                if (s > best) { best = s; best_i = matches[m].agent_idx; }
            }

            /* Assign best candidate or fall back to default */
            if (best_i >= 0) {
                snprintf(step->agent_id, AR_MAX_ID_LEN,
                         "%s", r->agents[best_i].id);
                snprintf(step->agent_name, AR_MAX_NAME_LEN,
                         "%s", r->agents[best_i].name);
                step->score = best;
            } else if (req->default_agent_id) {
                const ArAgent *da = ar_get_agent(r, req->default_agent_id);
                if (da) {
                    snprintf(step->agent_id, AR_MAX_ID_LEN, "%s", da->id);
                    snprintf(step->agent_name, AR_MAX_NAME_LEN,
                             "%s", da->name);
                    step->score = 0.0f;
                }
            }
        }

        out->step_count++;
    }

    return 0;
}

#include "internal.h"
#include <string.h>
#include <stdio.h>

int ar_register(ArRouter *r, const ArAgent *a)
{
    if (!r || !a || r->agent_count >= AR_MAX_AGENTS)
        return -1;
    r->agents[r->agent_count++] = *a;
    return 0;
}

int ar_agent_count(const ArRouter *r)
{
    return r ? r->agent_count : 0;
}

const ArAgent *ar_get_agent(const ArRouter *r, const char *id)
{
    if (!r || !id) return NULL;
    for (int i = 0; i < r->agent_count; i++) {
        if (strcmp(r->agents[i].id, id) == 0)
            return &r->agents[i];
    }
    return NULL;
}

int ar_collect_skills(const ArRouter *r,
                      char out[][AR_MAX_SKILL_LEN], int max_out)
{
    int n = 0;
    for (int i = 0; i < r->agent_count; i++) {
        const ArAgent *a = &r->agents[i];
        for (int j = 0; j < a->skill_count; j++) {
            int dup = 0;
            for (int k = 0; k < n; k++) {
                if (strcmp(out[k], a->skills[j]) == 0) { dup = 1; break; }
            }
            if (!dup && n < max_out) {
                snprintf(out[n], AR_MAX_SKILL_LEN, "%s", a->skills[j]);
                n++;
            }
        }
    }
    return n;
}

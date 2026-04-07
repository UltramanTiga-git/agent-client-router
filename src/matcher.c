#include "internal.h"
#include <string.h>

int ar_find_candidates(const ArAgent *agents, int agent_count,
                       const ArSubTask *task,
                       ArMatch *out, int max_out)
{
    if (!agents || !task || !out) return -1;
    int n = 0;

    for (int i = 0; i < agent_count && n < max_out; i++) {
        int matched = 0;
        for (int r = 0; r < task->skill_count; r++) {
            for (int s = 0; s < agents[i].skill_count; s++) {
                if (strcmp(task->required_skills[r],
                           agents[i].skills[s]) == 0) {
                    matched++;
                    break;
                }
            }
        }
        if (matched > 0) {
            out[n].agent_idx   = i;
            out[n].match_ratio = (float)matched / (float)task->skill_count;
            n++;
        }
    }
    return n;
}

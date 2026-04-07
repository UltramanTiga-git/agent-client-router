#include "internal.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

/* ── Phase definitions ───────────────────────────── */

typedef struct {
    const char *name;
    const char *desc;
    const char *task_kw[12];
    int         task_kw_n;
    const char *skill_kw[12];
    int         skill_kw_n;
} Phase;

static const Phase PHASES[] = {
    {"collect",
     "Collect and gather required information",
     {"search", "find", "collect", "gather", "browse", "lookup",
      "scrape", "crawl", "fetch", "download", "market", "data"},
     12,
     {"search", "collect", "gather", "crawl", "scrape",
      "fetch", "browse", "web", "data_col", "market"},
     10},

    {"process",
     "Analyze and process the information",
     {"analyze", "analysis", "process", "evaluate", "compare",
      "assess", "examine", "compute", "classify", "trend", "insight"},
     11,
     {"analy", "process", "evaluat", "compar", "assess",
      "classif", "compute", "trend", "data_proc"},
     9},

    {"generate",
     "Generate the final output",
     {"write", "generate", "create", "compose", "summarize",
      "report", "format", "translate", "design", "produce", "draft", "output"},
     12,
     {"writ", "generat", "creat", "compos", "summar",
      "report", "format", "translat", "design"},
     9}
};

#define PHASE_COUNT ((int)(sizeof(PHASES) / sizeof(PHASES[0])))

/* ── Helpers ─────────────────────────────────────── */

static int contains_ci(const char *hay, const char *needle)
{
    size_t hlen = strlen(hay), nlen = strlen(needle);
    if (nlen == 0 || nlen > hlen) return 0;
    for (size_t i = 0; i <= hlen - nlen; i++) {
        int ok = 1;
        for (size_t j = 0; j < nlen; j++) {
            if (tolower((unsigned char)hay[i + j]) !=
                tolower((unsigned char)needle[j])) {
                ok = 0;
                break;
            }
        }
        if (ok) return 1;
    }
    return 0;
}

static int task_hits_phase(const char *task, const Phase *p)
{
    for (int i = 0; i < p->task_kw_n; i++)
        if (contains_ci(task, p->task_kw[i])) return 1;
    return 0;
}

static int skill_in_phase(const char *skill, const Phase *p)
{
    for (int i = 0; i < p->skill_kw_n; i++)
        if (contains_ci(skill, p->skill_kw[i])) return 1;
    return 0;
}

/* ── Default rule-based decomposer ───────────────── */

int ar_decompose_default(const char *task,
                         const char **skills, int skill_count,
                         ArSubTask *out, int max_out)
{
    if (!task || !out || max_out <= 0) return -1;
    int n = 0;

    for (int p = 0; p < PHASE_COUNT && n < max_out; p++) {
        if (!task_hits_phase(task, &PHASES[p])) continue;

        ArSubTask *st = &out[n];
        snprintf(st->description, AR_MAX_DESC_LEN, "%s", PHASES[p].desc);
        st->skill_count = 0;

        for (int s = 0; s < skill_count && st->skill_count < AR_MAX_SKILLS; s++) {
            if (skill_in_phase(skills[s], &PHASES[p])) {
                snprintf(st->required_skills[st->skill_count],
                         AR_MAX_SKILL_LEN, "%s", skills[s]);
                st->skill_count++;
            }
        }
        if (st->skill_count > 0) n++;
    }

    /* Fallback: no phase matched → single task with all skills */
    if (n == 0 && skill_count > 0 && max_out > 0) {
        ArSubTask *st = &out[0];
        snprintf(st->description, AR_MAX_DESC_LEN, "Execute the requested task");
        st->skill_count = 0;
        for (int s = 0; s < skill_count && st->skill_count < AR_MAX_SKILLS; s++) {
            snprintf(st->required_skills[st->skill_count],
                     AR_MAX_SKILL_LEN, "%s", skills[s]);
            st->skill_count++;
        }
        n = 1;
    }

    return n;
}

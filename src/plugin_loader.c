#include "internal.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ── Minimal JSON helpers (handles only the subset we need) ── */

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static const char *read_str(const char *p, char *buf, int cap)
{
    if (*p != '"') return NULL;
    p++;
    int i = 0;
    while (*p && *p != '"') {
        if (*p == '\\') { p++; if (!*p) return NULL; }
        if (i < cap - 1) buf[i++] = *p;
        p++;
    }
    buf[i] = '\0';
    return (*p == '"') ? p + 1 : NULL;
}

static const char *read_num(const char *p, float *out)
{
    char buf[32];
    int i = 0;
    if (*p == '-') buf[i++] = *p++;
    while ((*p >= '0' && *p <= '9') || *p == '.') {
        if (i < 31) buf[i++] = *p;
        p++;
    }
    buf[i] = '\0';
    *out = (float)atof(buf);
    return p;
}

static const char *skip_value(const char *p)
{
    p = skip_ws(p);
    if (*p == '"') {
        p++;
        while (*p && *p != '"') { if (*p == '\\') p++; p++; }
        return *p ? p + 1 : p;
    }
    if (*p == '[' || *p == '{') {
        char open = *p, close = (open == '[') ? ']' : '}';
        int depth = 1;
        p++;
        while (*p && depth > 0) {
            if (*p == open)  depth++;
            if (*p == close) depth--;
            if (*p == '"') { p++; while (*p && *p != '"') { if (*p == '\\') p++; p++; } }
            p++;
        }
        return p;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']') p++;
    return p;
}

/* ── Public API ──────────────────────────────────── */

int ar_load_json(ArRouter *r, const char *json)
{
    if (!r || !json) return -1;
    const char *p = skip_ws(json);
    if (*p != '[') return -1;
    p = skip_ws(p + 1);

    int loaded = 0;

    while (*p && *p != ']') {
        if (*p == ',') { p = skip_ws(p + 1); continue; }
        if (*p != '{') return loaded;
        p = skip_ws(p + 1);

        ArAgent agent;
        memset(&agent, 0, sizeof(agent));

        while (*p && *p != '}') {
            if (*p == ',') { p = skip_ws(p + 1); continue; }

            char key[64] = {0};
            p = read_str(p, key, sizeof(key));
            if (!p) return loaded;
            p = skip_ws(p);
            if (*p != ':') return loaded;
            p = skip_ws(p + 1);

            if (strcmp(key, "id") == 0) {
                p = read_str(p, agent.id, AR_MAX_ID_LEN);
            } else if (strcmp(key, "name") == 0) {
                p = read_str(p, agent.name, AR_MAX_NAME_LEN);
            } else if (strcmp(key, "success_rate") == 0) {
                p = read_num(p, &agent.success_rate);
            } else if (strcmp(key, "latency") == 0) {
                p = read_num(p, &agent.latency);
            } else if (strcmp(key, "cost") == 0) {
                p = read_num(p, &agent.cost);
            } else if (strcmp(key, "skills") == 0) {
                if (*p != '[') return loaded;
                p = skip_ws(p + 1);
                while (*p && *p != ']') {
                    if (*p == ',') { p = skip_ws(p + 1); continue; }
                    if (agent.skill_count < AR_MAX_SKILLS) {
                        p = read_str(p, agent.skills[agent.skill_count],
                                     AR_MAX_SKILL_LEN);
                        if (!p) return loaded;
                        agent.skill_count++;
                    } else {
                        p = skip_value(p);
                    }
                    p = skip_ws(p);
                }
                if (*p == ']') p++;
            } else {
                p = skip_value(p);
            }
            if (!p) return loaded;
            p = skip_ws(p);
        }

        if (*p == '}') p = skip_ws(p + 1);

        if (agent.id[0]) {
            ar_register(r, &agent);
            loaded++;
        }
    }

    return loaded;
}

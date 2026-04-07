#include <stdio.h>
#include <string.h>
#include "agent_router.h"

static int passed, failed;

#define CHECK(cond, msg) do {                        \
    if (cond) { printf("  PASS: %s\n", msg); passed++; } \
    else      { printf("  FAIL: %s\n", msg); failed++; } \
} while (0)

/* ── Registry ────────────────────────────────────── */

static void test_registry(void)
{
    printf("\n--- Registry ---\n");
    ArRouter *r = ar_router_create(NULL);

    ArAgent a = {0};
    snprintf(a.id, AR_MAX_ID_LEN, "test-001");
    snprintf(a.name, AR_MAX_NAME_LEN, "Test Agent");
    snprintf(a.skills[0], AR_MAX_SKILL_LEN, "testing");
    a.skill_count  = 1;
    a.success_rate = 0.9f;

    CHECK(ar_register(r, &a) == 0,              "register agent");
    CHECK(ar_agent_count(r) == 1,               "agent count == 1");
    CHECK(ar_get_agent(r, "test-001") != NULL,  "get by id");
    CHECK(ar_get_agent(r, "nope") == NULL,      "get nonexistent → NULL");

    ar_router_destroy(r);
}

/* ── Planning ────────────────────────────────────── */

static void test_plan(void)
{
    printf("\n--- Planning ---\n");
    ArRouter *r = ar_router_create(NULL);

    ArAgent a1 = {"search-001", "Searcher",
                  {{"web_search"}, {"data_collection"}}, 2,
                  0.90f, 0.30f, 0.10f};
    ArAgent a2 = {"writer-001", "Writer",
                  {{"writing"}, {"summarization"}}, 2,
                  0.85f, 0.20f, 0.10f};

    ar_register(r, &a1);
    ar_register(r, &a2);

    ArPlanRequest req = {0};
    req.task = "Search for data and write a summary report";
    req.debug_scores = 1;

    ArPlan plan;
    int ret = ar_plan(r, &req, &plan);
    CHECK(ret == 0,                        "plan succeeds");
    CHECK(plan.step_count > 0,             "plan has steps");
    CHECK(strlen(plan.steps[0].agent_id) > 0,
                                           "step 0 has agent");

    for (int i = 0; i < plan.step_count; i++)
        printf("    Step %d: %s -> %s (%.3f)\n",
               i + 1, plan.steps[i].task.description,
               plan.steps[i].agent_name, plan.steps[i].score);

    ar_router_destroy(r);
}

/* ── JSON loader ─────────────────────────────────── */

static void test_json(void)
{
    printf("\n--- JSON Loader ---\n");
    ArRouter *r = ar_router_create(NULL);

    const char *json =
        "[{\"id\":\"json-001\",\"name\":\"JSON Agent\","
        "\"skills\":[\"parsing\",\"validation\"],"
        "\"success_rate\":0.95,\"latency\":0.1,\"cost\":0.05}]";

    int n = ar_load_json(r, json);
    CHECK(n == 1,                                "loaded 1 agent");
    CHECK(ar_agent_count(r) == 1,                "count == 1");

    const ArAgent *a = ar_get_agent(r, "json-001");
    CHECK(a != NULL,                             "find json agent");
    CHECK(a && a->skill_count == 2,              "has 2 skills");
    CHECK(a && strcmp(a->skills[0], "parsing") == 0,
                                                 "skill[0] = parsing");

    ar_router_destroy(r);
}

/* ── Force assignment ────────────────────────────── */

static void test_force(void)
{
    printf("\n--- Force Assignment ---\n");
    ArRouter *r = ar_router_create(NULL);

    ArAgent a1 = {"agent-a", "Agent A",
                  {{"web_search"}, {"data_collection"}}, 2,
                  0.90f, 0.30f, 0.10f};
    ArAgent a2 = {"agent-b", "Agent B",
                  {{"writing"}, {"summarization"}}, 2,
                  0.80f, 0.20f, 0.10f};
    ar_register(r, &a1);
    ar_register(r, &a2);

    ArForceAssign fa = {"Collect", "agent-b"};
    ArPlanRequest req = {0};
    req.task = "Search and collect data then write a report";
    req.force_assigns = &fa;
    req.force_count   = 1;

    ArPlan plan;
    ar_plan(r, &req, &plan);
    int found = 0;
    for (int i = 0; i < plan.step_count; i++) {
        if (strstr(plan.steps[i].task.description, "Collect") &&
            strcmp(plan.steps[i].agent_id, "agent-b") == 0)
            found = 1;
    }
    CHECK(found, "force assignment applied");

    ar_router_destroy(r);
}

/* ── Custom decomposer hook ──────────────────────── */

static int mock_decomposer(const char *task, const char **skills,
                           int skill_count, ArSubTask *out,
                           int max_out, void *ctx)
{
    (void)task; (void)skills; (void)skill_count; (void)max_out;
    int *called = (int *)ctx;
    *called = 1;
    snprintf(out[0].description, AR_MAX_DESC_LEN, "mock task");
    snprintf(out[0].required_skills[0], AR_MAX_SKILL_LEN, "web_search");
    out[0].skill_count = 1;
    return 1;
}

static void test_custom_decomposer(void)
{
    printf("\n--- Custom Decomposer ---\n");
    ArRouter *r = ar_router_create(NULL);

    ArAgent a = {"x", "X", {{"web_search"}}, 1, 0.9f, 0.1f, 0.1f};
    ar_register(r, &a);

    int called = 0;
    ar_set_decomposer(r, mock_decomposer, &called);

    ArPlanRequest req = {0};
    req.task = "anything";
    ArPlan plan;
    ar_plan(r, &req, &plan);

    CHECK(called == 1,         "custom decomposer invoked");
    CHECK(plan.step_count == 1, "produced 1 step");

    ar_router_destroy(r);
}

/* ── Main ────────────────────────────────────────── */

int main(void)
{
    passed = failed = 0;

    test_registry();
    test_plan();
    test_json();
    test_force();
    test_custom_decomposer();

    printf("\n=============================\n");
    printf("Results: %d passed, %d failed\n", passed, failed);
    printf("=============================\n");
    return failed ? 1 : 0;
}

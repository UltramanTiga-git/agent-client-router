#include <stdio.h>
#include "agent_router.h"

static void print_plan(const ArPlan *plan)
{
    printf("\n=== Workflow Plan (%d steps) ===\n\n", plan->step_count);
    for (int i = 0; i < plan->step_count; i++) {
        const ArPlanStep *s = &plan->steps[i];
        printf("  Step %d: %s\n", i + 1, s->task.description);
        printf("          skills: ");
        for (int j = 0; j < s->task.skill_count; j++)
            printf("%s%s", j ? ", " : "", s->task.required_skills[j]);
        printf("\n");
        printf("          -> %s (%s)  score=%.3f  candidates=%d\n\n",
               s->agent_name, s->agent_id, s->score, s->candidate_count);
    }
}

int main(void)
{
    ArRouter *router = ar_router_create(NULL);

    /* Register agents — same agents as the server-side agent-router */
    ArAgent agents[] = {
        {"web-search-001", "Web Search Agent",
         {{"web_search"}, {"data_collection"}, {"market_research"}}, 3,
         0.93f, 0.35f, 0.15f},

        {"analysis-001", "Analysis Agent",
         {{"analysis"}, {"trend_analysis"}, {"data_processing"}}, 3,
         0.91f, 0.40f, 0.20f},

        {"report-001", "Report Agent",
         {{"report_generation"}, {"writing"}, {"summarization"}}, 3,
         0.88f, 0.25f, 0.10f}
    };

    for (int i = 0; i < 3; i++)
        ar_register(router, &agents[i]);

    printf("Registered %d agents.\n", ar_agent_count(router));

    /* Plan the same demo task as the server-side project */
    ArPlanRequest req = {0};
    req.task = "Analyze AI startup market in Africa and create a report";
    req.debug_scores = 1;

    ArPlan plan;
    if (ar_plan(router, &req, &plan) == 0)
        print_plan(&plan);
    else
        printf("Planning failed.\n");

    ar_router_destroy(router);
    return 0;
}

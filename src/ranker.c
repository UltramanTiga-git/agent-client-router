#include "internal.h"

ArConfig ar_default_config(void)
{
    ArConfig c;
    c.w_skill_match  =  0.60f;
    c.w_success_rate =  0.30f;
    c.w_latency      = -0.05f;
    c.w_cost         = -0.05f;
    return c;
}

/*
 * score = w_skill * match_ratio
 *       + w_success * success_rate
 *       + w_latency * latency       (negative weight → penalty)
 *       + w_cost    * cost           (negative weight → penalty)
 */
float ar_score(const ArConfig *cfg, const ArAgent *a, float match_ratio)
{
    return cfg->w_skill_match  * match_ratio
         + cfg->w_success_rate * a->success_rate
         + cfg->w_latency      * a->latency
         + cfg->w_cost         * a->cost;
}

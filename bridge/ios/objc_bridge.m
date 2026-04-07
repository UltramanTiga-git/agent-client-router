/*
 * Objective-C bridge — add to your Xcode project together with the
 * static library (libagent_router.a) and the public header.
 *
 * Swift usage (via bridging header):
 *   let router = ARRouter()
 *   router.registerAgent(id: "search-001", name: "Searcher",
 *                        skills: ["web_search"], successRate: 0.9,
 *                        latency: 0.3, cost: 0.1)
 *   if let plan = router.plan(task: "Search data and write report") {
 *       print(plan)
 *   }
 */
#import <Foundation/Foundation.h>
#import "agent_router.h"

@interface ARRouter : NSObject

@property (nonatomic, readonly) int agentCount;

- (instancetype)init;
- (instancetype)initWithSkillWeight:(float)skill
                      successWeight:(float)success
                      latencyWeight:(float)latency
                         costWeight:(float)cost;

- (BOOL)registerAgentWithId:(NSString *)agentId
                       name:(NSString *)name
                     skills:(NSArray<NSString *> *)skills
                successRate:(float)successRate
                    latency:(float)latency
                       cost:(float)cost;

- (BOOL)loadAgentsFromJSON:(NSString *)json;

- (nullable NSDictionary *)planTask:(NSString *)task
                        debugScores:(BOOL)debug;
@end

@implementation ARRouter {
    ArRouter *_router;
}

- (instancetype)init
{
    self = [super init];
    if (self) _router = ar_router_create(NULL);
    return self;
}

- (instancetype)initWithSkillWeight:(float)skill
                      successWeight:(float)success
                      latencyWeight:(float)latency
                         costWeight:(float)cost
{
    self = [super init];
    if (self) {
        ArConfig cfg = {skill, success, latency, cost};
        _router = ar_router_create(&cfg);
    }
    return self;
}

- (void)dealloc
{
    if (_router) { ar_router_destroy(_router); _router = NULL; }
}

- (int)agentCount { return ar_agent_count(_router); }

- (BOOL)registerAgentWithId:(NSString *)agentId
                       name:(NSString *)name
                     skills:(NSArray<NSString *> *)skills
                successRate:(float)successRate
                    latency:(float)latency
                       cost:(float)cost
{
    ArAgent agent = {0};
    snprintf(agent.id,   AR_MAX_ID_LEN,   "%s", agentId.UTF8String);
    snprintf(agent.name, AR_MAX_NAME_LEN, "%s", name.UTF8String);

    agent.skill_count = (int)MIN(skills.count, (NSUInteger)AR_MAX_SKILLS);
    for (int i = 0; i < agent.skill_count; i++)
        snprintf(agent.skills[i], AR_MAX_SKILL_LEN, "%s",
                 skills[i].UTF8String);

    agent.success_rate = successRate;
    agent.latency      = latency;
    agent.cost         = cost;
    return ar_register(_router, &agent) == 0;
}

- (BOOL)loadAgentsFromJSON:(NSString *)json
{
    return ar_load_json(_router, json.UTF8String) >= 0;
}

- (nullable NSDictionary *)planTask:(NSString *)task
                        debugScores:(BOOL)debug
{
    ArPlanRequest req = {0};
    req.task         = task.UTF8String;
    req.debug_scores = debug ? 1 : 0;

    ArPlan plan;
    if (ar_plan(_router, &req, &plan) != 0) return nil;

    NSMutableArray *steps =
        [NSMutableArray arrayWithCapacity:plan.step_count];

    for (int i = 0; i < plan.step_count; i++) {
        const ArPlanStep *s = &plan.steps[i];

        NSMutableArray *skillArr =
            [NSMutableArray arrayWithCapacity:s->task.skill_count];
        for (int j = 0; j < s->task.skill_count; j++)
            [skillArr addObject:@(s->task.required_skills[j])];

        NSMutableDictionary *step = [@{
            @"task":            @(s->task.description),
            @"agent_id":        @(s->agent_id),
            @"agent_name":      @(s->agent_name),
            @"score":           @(s->score),
            @"required_skills": skillArr,
            @"candidate_count": @(s->candidate_count)
        } mutableCopy];

        if (debug && s->candidate_count > 0) {
            int n = s->candidate_count < AR_MAX_CANDIDATES
                        ? s->candidate_count : AR_MAX_CANDIDATES;
            NSMutableArray *cands = [NSMutableArray arrayWithCapacity:n];
            for (int j = 0; j < n; j++)
                [cands addObject:@{
                    @"agent_id": @(s->candidates[j].agent_id),
                    @"score":    @(s->candidates[j].score)
                }];
            step[@"candidates"] = cands;
        }

        [steps addObject:step];
    }

    return @{@"steps": steps};
}

@end

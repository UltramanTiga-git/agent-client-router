import Foundation

/// Minimal iOS demo — call from AppDelegate or SwiftUI App.
/// Add a bridging header with: #import "objc_bridge.m" or #import "agent_router.h"
func runAgentRouterDemo() {
    let router = ARRouter()

    router.registerAgent(
        id: "web-search-001", name: "Web Search Agent",
        skills: ["web_search", "data_collection", "market_research"],
        successRate: 0.93, latency: 0.35, cost: 0.15)

    router.registerAgent(
        id: "analysis-001", name: "Analysis Agent",
        skills: ["analysis", "trend_analysis", "data_processing"],
        successRate: 0.91, latency: 0.40, cost: 0.20)

    router.registerAgent(
        id: "report-001", name: "Report Agent",
        skills: ["report_generation", "writing", "summarization"],
        successRate: 0.88, latency: 0.25, cost: 0.10)

    if let plan = router.plan(
        task: "Analyze AI startup market in Africa and create a report",
        debugScores: true)
    {
        guard let steps = plan["steps"] as? [[String: Any]] else { return }
        for (i, step) in steps.enumerated() {
            let task  = step["task"]       as? String ?? ""
            let agent = step["agent_name"] as? String ?? ""
            let score = step["score"]      as? Float  ?? 0
            print("Step \(i+1): \(task) → \(agent) (score=\(score))")
        }
    }
}

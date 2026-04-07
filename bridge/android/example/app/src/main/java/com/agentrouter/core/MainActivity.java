package com.agentrouter.core;

import android.app.Activity;
import android.os.Bundle;
import android.util.Log;

/**
 * Minimal Activity demonstrating agent-router-mobile on Android.
 * No network, no permissions — just pure on-device routing.
 */
public class MainActivity extends Activity {

    private static final String TAG = "AgentRouter";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        try (NativeRouter router = new NativeRouter()) {

            router.registerAgent("web-search-001", "Web Search Agent",
                    new String[]{"web_search", "data_collection", "market_research"},
                    0.93f, 0.35f, 0.15f);

            router.registerAgent("analysis-001", "Analysis Agent",
                    new String[]{"analysis", "trend_analysis", "data_processing"},
                    0.91f, 0.40f, 0.20f);

            router.registerAgent("report-001", "Report Agent",
                    new String[]{"report_generation", "writing", "summarization"},
                    0.88f, 0.25f, 0.10f);

            // OR: load from JSON
            // router.loadAgentsFromJson(readJsonFromAssets("agents.json"));

            String plan = router.plan(
                    "Analyze AI startup market in Africa and create a report", true);

            Log.i(TAG, "Plan result: " + plan);
        }
    }
}

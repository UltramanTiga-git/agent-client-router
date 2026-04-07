package com.agentrouter.core;

/**
 * Android wrapper for the agent-router-mobile C library.
 *
 * Usage:
 *   NativeRouter router = new NativeRouter();
 *   router.registerAgent("search-001", "Searcher",
 *       new String[]{"web_search", "data_collection"}, 0.93f, 0.35f, 0.15f);
 *   String plan = router.plan("Search data and write a report", true);
 *   router.close();
 */
public class NativeRouter implements AutoCloseable {

    static { System.loadLibrary("agent_router"); }

    private long nativePtr;

    public NativeRouter() {
        nativePtr = nativeCreate();
        if (nativePtr == 0) throw new RuntimeException("Failed to create router");
    }

    public void registerAgent(String id, String name, String[] skills,
                              float successRate, float latency, float cost) {
        checkNotClosed();
        nativeRegister(nativePtr, id, name, skills, successRate, latency, cost);
    }

    public int loadAgentsFromJson(String json) {
        checkNotClosed();
        return nativeLoadJson(nativePtr, json);
    }

    /** Returns a JSON string with the plan, e.g. {"steps":[...]} */
    public String plan(String task, boolean debugScores) {
        checkNotClosed();
        return nativePlan(nativePtr, task, debugScores);
    }

    @Override
    public void close() {
        if (nativePtr != 0) {
            nativeDestroy(nativePtr);
            nativePtr = 0;
        }
    }

    private void checkNotClosed() {
        if (nativePtr == 0) throw new IllegalStateException("Router already closed");
    }

    /* ── Native methods (implemented in jni_bridge.c) ─── */

    private native long   nativeCreate();
    private native void   nativeDestroy(long ptr);
    private native int    nativeRegister(long ptr, String id, String name,
                                         String[] skills, float sr, float lat, float cost);
    private native int    nativeLoadJson(long ptr, String json);
    private native String nativePlan(long ptr, String task, boolean debug);
}

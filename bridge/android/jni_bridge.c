/*
 * JNI bridge — drop into your Android NDK project.
 *
 * Java side:
 *   package com.agentrouter.core;
 *   public class NativeRouter {
 *       static { System.loadLibrary("agent_router"); }
 *       public native long   nativeCreate();
 *       public native void   nativeDestroy(long ptr);
 *       public native int    nativeRegister(long ptr, String id, String name,
 *                                           String[] skills, float sr, float lat, float cost);
 *       public native int    nativeLoadJson(long ptr, String json);
 *       public native String nativePlan(long ptr, String task, boolean debug);
 *   }
 */
#include <jni.h>
#include <string.h>
#include <stdio.h>
#include "agent_router.h"

#define JNI_FN(name) Java_com_agentrouter_core_NativeRouter_##name

JNIEXPORT jlong JNICALL
JNI_FN(nativeCreate)(JNIEnv *env, jobject thiz)
{
    (void)env; (void)thiz;
    return (jlong)(intptr_t)ar_router_create(NULL);
}

JNIEXPORT void JNICALL
JNI_FN(nativeDestroy)(JNIEnv *env, jobject thiz, jlong ptr)
{
    (void)env; (void)thiz;
    ar_router_destroy((ArRouter *)(intptr_t)ptr);
}

JNIEXPORT jint JNICALL
JNI_FN(nativeRegister)(JNIEnv *env, jobject thiz, jlong ptr,
                       jstring jid, jstring jname, jobjectArray jskills,
                       jfloat sr, jfloat lat, jfloat cost)
{
    (void)thiz;
    ArRouter *r = (ArRouter *)(intptr_t)ptr;
    ArAgent agent;
    memset(&agent, 0, sizeof(agent));

    const char *id   = (*env)->GetStringUTFChars(env, jid, NULL);
    const char *name = (*env)->GetStringUTFChars(env, jname, NULL);
    snprintf(agent.id,   AR_MAX_ID_LEN,   "%s", id);
    snprintf(agent.name, AR_MAX_NAME_LEN, "%s", name);
    (*env)->ReleaseStringUTFChars(env, jid, id);
    (*env)->ReleaseStringUTFChars(env, jname, name);

    int sn = (*env)->GetArrayLength(env, jskills);
    agent.skill_count = sn < AR_MAX_SKILLS ? sn : AR_MAX_SKILLS;
    for (int i = 0; i < agent.skill_count; i++) {
        jstring js = (jstring)(*env)->GetObjectArrayElement(env, jskills, i);
        const char *s = (*env)->GetStringUTFChars(env, js, NULL);
        snprintf(agent.skills[i], AR_MAX_SKILL_LEN, "%s", s);
        (*env)->ReleaseStringUTFChars(env, js, s);
    }

    agent.success_rate = sr;
    agent.latency      = lat;
    agent.cost         = cost;
    return ar_register(r, &agent);
}

JNIEXPORT jint JNICALL
JNI_FN(nativeLoadJson)(JNIEnv *env, jobject thiz, jlong ptr, jstring jjson)
{
    (void)thiz;
    ArRouter *r = (ArRouter *)(intptr_t)ptr;
    const char *json = (*env)->GetStringUTFChars(env, jjson, NULL);
    int ret = ar_load_json(r, json);
    (*env)->ReleaseStringUTFChars(env, jjson, json);
    return ret;
}

JNIEXPORT jstring JNICALL
JNI_FN(nativePlan)(JNIEnv *env, jobject thiz, jlong ptr,
                   jstring jtask, jboolean debug)
{
    (void)thiz;
    ArRouter *r = (ArRouter *)(intptr_t)ptr;
    const char *task = (*env)->GetStringUTFChars(env, jtask, NULL);

    ArPlanRequest req;
    memset(&req, 0, sizeof(req));
    req.task         = task;
    req.debug_scores = debug ? 1 : 0;

    ArPlan plan;
    int ret = ar_plan(r, &req, &plan);
    (*env)->ReleaseStringUTFChars(env, jtask, task);

    if (ret != 0)
        return (*env)->NewStringUTF(env, "{\"error\":\"plan failed\"}");

    char buf[4096];
    int off = 0;
    off += snprintf(buf + off, sizeof(buf) - off, "{\"steps\":[");
    for (int i = 0; i < plan.step_count; i++) {
        const ArPlanStep *s = &plan.steps[i];
        if (i) off += snprintf(buf + off, sizeof(buf) - off, ",");
        off += snprintf(buf + off, sizeof(buf) - off,
            "{\"task\":\"%s\",\"agent_id\":\"%s\","
            "\"agent_name\":\"%s\",\"score\":%.3f,\"candidates\":%d}",
            s->task.description, s->agent_id,
            s->agent_name, s->score, s->candidate_count);
    }
    off += snprintf(buf + off, sizeof(buf) - off, "]}");

    return (*env)->NewStringUTF(env, buf);
}

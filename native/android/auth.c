// <auth> on Android: the externs Eskiu calls, into EskiuAuth (Java) through JNI.
#include <jni.h>
#include "ui_native.h"

static jclass auth_class(JNIEnv *env, jmethodID *method, const char *name, const char *signature) {
    jclass type = ui_find_class("org.eskiu.auth.EskiuAuth");
    *method = type ? (*env)->GetStaticMethodID(env, type, name, signature) : NULL;
    return type;
}

void auth_native_open(const char *url, const char *redirect, const char *state, int private_session) {
    (void)redirect; (void)state; (void)private_session;
    JNIEnv *env = ui_jni_env();
    jmethodID method;
    jclass type = auth_class(env, &method, "open", "(Ljava/lang/String;)V");
    if (!method) return;
    jstring text = (*env)->NewStringUTF(env, url);
    (*env)->CallStaticVoidMethod(env, type, method, text);
    (*env)->DeleteLocalRef(env, text);
    (*env)->DeleteLocalRef(env, type);
}

void auth_native_cancel(void) {
    JNIEnv *env = ui_jni_env();
    jmethodID method;
    jclass type = auth_class(env, &method, "cancel", "()V");
    if (!method) return;
    (*env)->CallStaticVoidMethod(env, type, method);
    (*env)->DeleteLocalRef(env, type);
}

int biometric_native_kind(void) {
    JNIEnv *env = ui_jni_env();
    jmethodID method;
    jclass type = auth_class(env, &method, "kind", "()I");
    if (!method) return 0;
    int kind = (*env)->CallStaticIntMethod(env, type, method);
    (*env)->DeleteLocalRef(env, type);
    return kind;
}

void biometric_native_check(const char *reason, int allow_passcode) {
    JNIEnv *env = ui_jni_env();
    jmethodID method;
    jclass type = auth_class(env, &method, "check", "(Ljava/lang/String;Z)V");
    if (!method) return;
    jstring text = (*env)->NewStringUTF(env, reason);
    (*env)->CallStaticVoidMethod(env, type, method, text, allow_passcode ? JNI_TRUE : JNI_FALSE);
    (*env)->DeleteLocalRef(env, text);
    (*env)->DeleteLocalRef(env, type);
}

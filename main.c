#include <android/log.h>
#include <android_native_app_glue.h>
#include <jni.h>

#define LOG_TAG "NativeActivity"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

void android_main(struct android_app *app) {
  JNIEnv *env;
  (*app->activity->vm)->AttachCurrentThread(app->activity->vm, &env, NULL);

  if (!env) {
    LOGE("Failed to attach current thread to Java VM");
    return;
  }

  jobject activity = app->activity->clazz;

  // Create Intent to launch MPVActivity
  jclass intentClass = (*env)->FindClass(env, "android/content/Intent");
  jmethodID intentConstructor =
      (*env)->GetMethodID(env, intentClass, "<init>", "()V");
  jobject intent = (*env)->NewObject(env, intentClass, intentConstructor);

  jmethodID setActionMethod =
      (*env)->GetMethodID(env, intentClass, "setAction",
                          "(Ljava/lang/String;)Landroid/content/Intent;");
  jstring action = (*env)->NewStringUTF(env, "android.intent.action.VIEW");
  (*env)->CallObjectMethod(env, intent, setActionMethod, action);
  (*env)->DeleteLocalRef(env, action);

  jmethodID setClassNameMethod = (*env)->GetMethodID(
      env, intentClass, "setClassName",
      "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;");
  jstring packageName = (*env)->NewStringUTF(env, "is.xyz.mpv");
  jstring className = (*env)->NewStringUTF(env, "is.xyz.mpv.MPVActivity");
  (*env)->CallObjectMethod(env, intent, setClassNameMethod, packageName,
                           className);
  (*env)->DeleteLocalRef(env, packageName);
  (*env)->DeleteLocalRef(env, className);

  jclass uriClass = (*env)->FindClass(env, "android/net/Uri");
  jmethodID parseMethod = (*env)->GetStaticMethodID(
      env, uriClass, "parse", "(Ljava/lang/String;)Landroid/net/Uri;");
  jstring hlsUrl = (*env)->NewStringUTF(
      env, "https://trt.daioncdn.net/trt-1/master.m3u8?app=web");
  jobject uri =
      (*env)->CallStaticObjectMethod(env, uriClass, parseMethod, hlsUrl);
  (*env)->DeleteLocalRef(env, hlsUrl);

  jmethodID setDataMethod =
      (*env)->GetMethodID(env, intentClass, "setData",
                          "(Landroid/net/Uri;)Landroid/content/Intent;");
  (*env)->CallObjectMethod(env, intent, setDataMethod, uri);
  (*env)->DeleteLocalRef(env, uri);

  // Start MPVActivity
  jclass contextClass = (*env)->GetObjectClass(env, activity);
  jmethodID startActivityMethod = (*env)->GetMethodID(
      env, contextClass, "startActivity", "(Landroid/content/Intent;)V");
  (*env)->CallVoidMethod(env, activity, startActivityMethod, intent);
  (*env)->DeleteLocalRef(env, intent);

  // Finish and remove the current task from recents
  jmethodID finishAndRemoveTaskMethod =
      (*env)->GetMethodID(env, contextClass, "finishAndRemoveTask", "()V");
  if (finishAndRemoveTaskMethod) {
    (*env)->CallVoidMethod(env, activity, finishAndRemoveTaskMethod);
  } else {
    LOGE("Failed to find finishAndRemoveTask method");
  }

  (*app->activity->vm)->DetachCurrentThread(app->activity->vm);

  LOGI("Launched MPVActivity and removed current task from recents");
}

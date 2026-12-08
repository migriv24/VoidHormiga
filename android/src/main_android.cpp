/* android/src/main_android.cpp — Void Hormiga on Android: the shell.
 *
 * NativeActivity glue + EGL/GLES3 + ImGui's android backend around HormigaApp,
 * in the phone front-end (src/phone/, okf/concepts/sections/mobile.md). Platform
 * glue only: the application is the same HormigaApp the desktop runs. The shape
 * is Interaction Combinators' android shell, which proved it on real phones.
 *
 * What differs from that template, and why:
 *   - THE PHONE FRONT-END. enable_phone() hands the app the platform keyboard
 *     (org.voidmaiz.MaizActivity) and the screen's density; the phone drives
 *     the keyboard itself each frame, so this shell must NOT also do it.
 *   - FONTS COME FROM THE APK. The desktop reads vendor/fonts beside its binary;
 *     an APK has no such folder, so build_apk.ps1 packs the faces as assets and
 *     they load from memory here, rasterized at the screen's density (the icons
 *     on the navigation bar and half the buttons are Font Awesome codepoints:
 *     without the merge they draw as blanks).
 *   - DATA lives in the app's private folder (internalDataPath).
 *   - NO HOST HOOKS for what a phone does not have here yet: no file dialogs,
 *     no shell, no opening URLs. The app treats an absent hook as "not on this
 *     device". */
#include "app/app.hpp"
#include "app/lan_share.hpp"   // sharing or joining keeps the screen on
#include "IconsFontAwesome6.h" // vendor/fonts: the icon codepoints

#include "imgui.h"
#include "imgui_impl_android.h"
#include "imgui_impl_opengl3.h"
#include "stb_image.h"

#include "platform/device_paths.hpp" // where this device keeps its files
#include "voidmaiz/documents.hpp" // the system picker and save dialog
#include "voidmaiz/lan.hpp"       // the Wi-Fi multicast lock: the phone hears the LAN beacon
#include "voidmaiz/location.hpp"  // where the phone is (the map asks, on a tap)
#include "voidmaiz/radio.hpp"     // Bluetooth LE and Wi-Fi Direct: members with no Wi-Fi in common
#include "voidmaiz/update.hpp"    // android_http: a phone has no curl
#include "voidmaiz/mobile.hpp"        // the safe area
#include "voidmaiz/textinputview.hpp" // maiz::android_text_input

#include <android/asset_manager.h>
#include <android/configuration.h>
#include <android/log.h>
#include <android/native_activity.h> // ANativeActivity_setWindowFlags
#include <android/window.h>          // AWINDOW_FLAG_KEEP_SCREEN_ON
#include <android_native_app_glue.h>
#include <jni.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <cstdlib> // setenv
#include <ctime>   // clock_gettime: when the screen may idle
#include <filesystem>
#include <memory>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "voidhormiga", __VA_ARGS__)

namespace {

/* ── ALL-FILES ACCESS (2026-12-04): the folder the apps share ────────────────
 * A .miga in shared storage, opened in place by every Hormiga app, is read and
 * written by path; Android 11+ allows that only with all-files access, which a
 * person grants on a Settings page (it has no dialog). Before 11 it is the
 * ordinary storage permission. Plain JNI on the activity, the system's own
 * classes only: nothing here needs a Java class of ours. */
struct Jni {
    JavaVM* vm = nullptr;
    JNIEnv* env = nullptr;
    bool attached = false;
    explicit Jni(ANativeActivity* a) : vm(a ? a->vm : nullptr) {
        if (!vm) return;
        if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
            if (vm->AttachCurrentThread(&env, nullptr) == JNI_OK) attached = true;
            else env = nullptr;
        }
    }
    ~Jni() {
        if (attached) vm->DetachCurrentThread();
    }
    bool failed() { // a Java exception, cleared: the answer is "no", never a crash
        if (!env->ExceptionCheck()) return false;
        env->ExceptionClear();
        return true;
    }
};

int sdk_int(JNIEnv* env) {
    jclass v = env->FindClass("android/os/Build$VERSION");
    if (!v) { env->ExceptionClear(); return 0; }
    jfieldID f = env->GetStaticFieldID(v, "SDK_INT", "I");
    const int n = f ? env->GetStaticIntField(v, f) : 0;
    if (!f) env->ExceptionClear();
    env->DeleteLocalRef(v);
    return n;
}

const char* kWriteStorage = "android.permission.WRITE_EXTERNAL_STORAGE";

bool android_files_access(ANativeActivity* a) {
    Jni j(a);
    if (!j.env || !a->clazz) return false;
    JNIEnv* env = j.env;
    if (sdk_int(env) >= 30) {
        jclass e = env->FindClass("android/os/Environment");
        if (!e) { env->ExceptionClear(); return false; }
        jmethodID m = env->GetStaticMethodID(e, "isExternalStorageManager", "()Z");
        const bool ok = m && env->CallStaticBooleanMethod(e, m);
        j.failed();
        env->DeleteLocalRef(e);
        return ok;
    }
    jclass c = env->GetObjectClass(a->clazz);
    jmethodID m = env->GetMethodID(c, "checkSelfPermission", "(Ljava/lang/String;)I");
    jstring perm = env->NewStringUTF(kWriteStorage);
    const int r = m ? env->CallIntMethod(a->clazz, m, perm) : -1;
    j.failed();
    env->DeleteLocalRef(perm);
    env->DeleteLocalRef(c);
    return r == 0; // PERMISSION_GRANTED
}

void android_ask_files_access(ANativeActivity* a) {
    Jni j(a);
    if (!j.env || !a->clazz) return;
    JNIEnv* env = j.env;
    jclass act = env->GetObjectClass(a->clazz);
    if (sdk_int(env) >= 30) {
        // Settings' page for THIS app's all-files access ("package:<ours>")
        jmethodID pkg = env->GetMethodID(act, "getPackageName", "()Ljava/lang/String;");
        jstring name = pkg ? (jstring)env->CallObjectMethod(a->clazz, pkg) : nullptr;
        if (j.failed() || !name) { env->DeleteLocalRef(act); return; }
        const char* cn = env->GetStringUTFChars(name, nullptr);
        const std::string uri_text = std::string("package:") + (cn ? cn : "");
        if (cn) env->ReleaseStringUTFChars(name, cn);
        jclass uri_c = env->FindClass("android/net/Uri");
        jclass intent_c = env->FindClass("android/content/Intent");
        if (!uri_c || !intent_c || j.failed()) { env->DeleteLocalRef(act); return; }
        jmethodID parse = env->GetStaticMethodID(uri_c, "parse", "(Ljava/lang/String;)Landroid/net/Uri;");
        jmethodID ctor = env->GetMethodID(intent_c, "<init>", "(Ljava/lang/String;Landroid/net/Uri;)V");
        jmethodID start = env->GetMethodID(act, "startActivity", "(Landroid/content/Intent;)V");
        if (!parse || !ctor || !start || j.failed()) { env->DeleteLocalRef(act); return; }
        jstring us = env->NewStringUTF(uri_text.c_str());
        jobject uri = env->CallStaticObjectMethod(uri_c, parse, us);
        jstring action = env->NewStringUTF("android.settings.MANAGE_APP_ALL_FILES_ACCESS_PERMISSION");
        jobject intent = uri ? env->NewObject(intent_c, ctor, action, uri) : nullptr;
        if (intent) env->CallVoidMethod(a->clazz, start, intent);
        if (j.failed()) { // a phone without that page: the general one
            jstring all = env->NewStringUTF("android.settings.MANAGE_ALL_FILES_ACCESS_PERMISSION");
            jmethodID ctor1 = env->GetMethodID(intent_c, "<init>", "(Ljava/lang/String;)V");
            jobject i2 = ctor1 ? env->NewObject(intent_c, ctor1, all) : nullptr;
            if (i2) env->CallVoidMethod(a->clazz, start, i2);
            j.failed();
        }
        env->DeleteLocalRef(act);
        return;
    }
    // before Android 11: the ordinary runtime prompt
    jmethodID req = env->GetMethodID(act, "requestPermissions", "([Ljava/lang/String;I)V");
    jclass str = env->FindClass("java/lang/String");
    if (req && str && !j.failed()) {
        jobjectArray arr = env->NewObjectArray(1, str, env->NewStringUTF(kWriteStorage));
        env->CallVoidMethod(a->clazz, req, arr, (jint)4207);
        j.failed();
    }
    env->DeleteLocalRef(act);
}

/* Where the device's shared storage begins: the primary volume, as every
 * Android since 4.2 mounts it for an app. */
std::filesystem::path shared_storage() {
    std::error_code ec;
    for (const char* p : {"/storage/emulated/0", "/sdcard"})
        if (std::filesystem::is_directory(p, ec)) return p;
    return {};
}

struct Shell {
    float density = 1.0f; // px per dp, for the touch gate's slop
    android_app* aapp = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    bool backends_ready = false; // window + EGL + imgui backends live
    bool app_ready = false;      // HormigaApp::init ran (once per process)
    HormigaApp app;
    /* THE SAFE AREA: the status bar, the cutout, the gesture strip. The surface
     * runs under all of them; 0.1.7 put its navigation bar there, where a
     * gesture phone takes every touch as "go home". Re-read twice a second:
     * rotation and a change of navigation mode move it. */
    maiz::SafeArea safe;
    int safe_age = 1 << 20;
    /* A PHONE THAT IS NOT TOUCHED DRAWS FOUR TIMES A SECOND (2026-12-07). This
     * shell drew a frame at every vsync, 60 to 120 a second, for as long as the
     * app was in front, whether anything moved or not: a phone left open on the
     * sharing screen, waiting for a laptop, emptied its battery doing nothing.
     * Now it draws at the screen's rate while something moves (a finger down, a
     * list gliding, text being typed, and `kLively` seconds after any touch or
     * system event, which covers a fling's coast and a screen's transition),
     * and otherwise wakes every `kIdleMs`: often enough that a request to join,
     * a member arriving or a sync's progress shows up within a quarter second. */
    double lively_until = 0.0;
    bool foreground = true;
    /* The Wi-Fi multicast lock (see backends_up): wanted while the LAN beacon
     * runs, held only while the app is in front, because a held lock keeps the
     * Wi-Fi chip waking for every broadcast on the network, screen off or not. */
    std::shared_ptr<std::unique_ptr<maiz::lan::MulticastLock>> lan_lock =
        std::make_shared<std::unique_ptr<maiz::lan::MulticastLock>>();
    bool lan_wanted = false;
    bool screen_kept = false; // FLAG_KEEP_SCREEN_ON, while sharing or joining
};

constexpr double kLively = 2.5;
constexpr int kIdleMs = 250;

double now_s() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void lively(Shell& s, double seconds = kLively) { s.lively_until = std::max(s.lively_until, now_s() + seconds); }

/* Take or let go of the lock to match what the app wants and where it is. */
void sync_lan_lock(Shell& s) {
    const bool hold = s.lan_wanted && s.foreground;
    if (!hold) {
        s.lan_lock->reset();
        return;
    }
    if (!*s.lan_lock) *s.lan_lock = std::make_unique<maiz::lan::MulticastLock>(s.aapp->activity, "voidhormiga-lan");
}

bool egl_init(Shell& s) {
    s.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (s.display == EGL_NO_DISPLAY || !eglInitialize(s.display, nullptr, nullptr)) return false;
    const EGLint attribs[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                              EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
    EGLConfig config;
    EGLint num = 0;
    if (!eglChooseConfig(s.display, attribs, &config, 1, &num) || num < 1) return false;
    EGLint format;
    eglGetConfigAttrib(s.display, config, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(s.aapp->window, 0, 0, format);
    s.surface = eglCreateWindowSurface(s.display, config, s.aapp->window, nullptr);
    const EGLint ctx_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    s.context = eglCreateContext(s.display, config, EGL_NO_CONTEXT, ctx_attribs);
    if (s.surface == EGL_NO_SURFACE || s.context == EGL_NO_CONTEXT) return false;
    return eglMakeCurrent(s.display, s.surface, s.surface, s.context) == EGL_TRUE;
}

void egl_term(Shell& s) {
    if (s.display != EGL_NO_DISPLAY) {
        eglMakeCurrent(s.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (s.context != EGL_NO_CONTEXT) eglDestroyContext(s.display, s.context);
        if (s.surface != EGL_NO_SURFACE) eglDestroySurface(s.display, s.surface);
        eglTerminate(s.display);
    }
    s.display = EGL_NO_DISPLAY;
    s.surface = EGL_NO_SURFACE;
    s.context = EGL_NO_CONTEXT;
}

/* One asset from the APK, in memory ImGui may own (it frees with IM_FREE). */
void* asset_bytes(AAssetManager* am, const char* name, int* size) {
    AAsset* a = AAssetManager_open(am, name, AASSET_MODE_BUFFER);
    if (!a) return nullptr;
    const off_t n = AAsset_getLength(a);
    void* buf = IM_ALLOC((size_t)n);
    const int got = AAsset_read(a, buf, (size_t)n);
    AAsset_close(a);
    if (got != n) {
        IM_FREE(buf);
        return nullptr;
    }
    *size = (int)n;
    return buf;
}

/* The desktop's faces (desktop.cpp), from the APK and at the screen's density. */
void load_fonts(AAssetManager* am, float density, HormigaApp& app) {
    ImGuiIO& io = ImGui::GetIO();
    int n = 0;
    ImFontConfig base;
    base.OversampleH = 2;
    base.OversampleV = 2;
    base.PixelSnapH = true;
    if (void* lato = asset_bytes(am, "fonts/Lato-Regular.ttf", &n))
        io.Fonts->AddFontFromMemoryTTF(lato, n, 16.0f * density, &base);
    else {
        LOGE("fonts/Lato-Regular.ttf missing from the APK: the default face, and NO icons");
        ImFontConfig fallback;
        fallback.SizePixels = 13.0f * density; // at least at the screen's size, not 13 px
        io.Fonts->AddFontDefault(&fallback);
        return;
    }
    static const ImWchar fa_range[] = {ICON_MIN_FA, ICON_MAX_16_FA, 0};
    ImFontConfig icons;
    icons.MergeMode = true;
    icons.PixelSnapH = true;
    icons.GlyphMinAdvanceX = 15.0f * density;
    if (void* fa = asset_bytes(am, "fonts/fa-solid-900.ttf", &n))
        io.Fonts->AddFontFromMemoryTTF(fa, n, 15.0f * density, &icons, fa_range);
    else
        LOGE("fonts/fa-solid-900.ttf missing from the APK: icons will draw blank");
    ImFontConfig mono;
    mono.OversampleH = 2;
    mono.OversampleV = 2;
    if (void* jb = asset_bytes(am, "fonts/JetBrainsMono.ttf", &n))
        app.mono_font = io.Fonts->AddFontFromMemoryTTF(jb, n, 15.0f * density, &mono);
}

/* A picture from the data folder, as a GLES3 texture (desktop.cpp's, for GLES). */
HormigaApp::HostTexture gl_load_texture(const std::string& abs_path) {
    HormigaApp::HostTexture t;
    int w = 0, h = 0, comp = 0;
    unsigned char* px = stbi_load(abs_path.c_str(), &w, &h, &comp, 4);
    if (!px) return t;
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    stbi_image_free(px);
    t.id = (unsigned long long)id;
    t.w = w;
    t.h = h;
    return t;
}

void backends_up(Shell& s) {
    if (s.backends_ready || !s.aapp->window) return;
    if (!egl_init(s)) {
        LOGE("EGL init failed");
        return;
    }
    ImGui_ImplAndroid_Init(s.aapp->window);
    ImGui_ImplOpenGL3_Init("#version 300 es");
    if (!s.app_ready) {
        // 160 dpi is 1x; IC measured that density alone still reads small on
        // glass, and the phone front-end's own sizes are design pixels
        const float dpi = (float)AConfiguration_getDensity(s.aapp->config);
        const float density = std::clamp(dpi > 0 ? dpi / 160.0f : 2.0f, 1.0f, 5.0f);
        load_fonts(s.aapp->activity->assetManager, density, s.app);
        s.density = density;
        HormigaApp& app = s.app;
        app.base_dir = s.aapp->activity->internalDataPath ? std::filesystem::path(s.aapp->activity->internalDataPath)
                                                          : std::filesystem::path("/data/local/tmp");
        app.ship_dir = app.base_dir; // nothing ships beside a .so: the guide and OKF are desktop-only
        // where this device keeps its files, said ONCE, before anything reads it:
        // the profile and joined databases inside the app's folder, never HOME
        // (a phone has none: 0.1.7 joined into "test/" under "/", 2026-09-25)
        hormiga::device::set(hormiga::device::phone(app.base_dir, shared_storage()));
        // Android has no /tmp, and std::filesystem::temp_directory_path falls
        // back to it: the share bundle could not be written. TMPDIR is what it
        // reads first, so every temp file lands inside the app's own folder.
        {
            std::error_code ec;
            const auto tmp = app.base_dir / "tmp";
            std::filesystem::create_directories(tmp, ec);
            setenv("TMPDIR", tmp.c_str(), 1);
        }
        android_app* aapp = s.aapp;
        // the system's picker and save dialog (voidmaiz/documents.hpp): asked
        // here, answered in render_frame, a frame or a minute later
        const std::string incoming = (app.base_dir / "incoming").string();
        app.on_pick_document = [aapp, incoming](int request, const std::string& mime) {
            return maiz::android_pick_document(aapp->activity, request, mime, incoming);
        };
        app.on_save_document = [aapp](int request, const std::string& src, const std::string& name) {
            return maiz::android_save_document(aapp->activity, request, src, name, "application/octet-stream");
        };
        app.on_quit = [aapp] { ANativeActivity_finish(aapp->activity); };
        app.on_files_access = [aapp] { return android_files_access(aapp->activity); };
        app.on_ask_files_access = [aapp] { android_ask_files_access(aapp->activity); };
        /* THE MAP ON A PHONE (2026-10-04). Tiles come over Android's own HTTP,
         * named as this app (OpenStreetMap asks every client to say who it is),
         * on the tile fetcher's worker threads; and the location holiday, which
         * asks for nothing until the map's locate button is pressed. */
        {
            auto http = maiz::update::android_http(aapp->activity, "VoidHormiga/" HORMIGA_VERSION " (Android; local-first outreach app)");
            app.on_http_get = [http](const std::string& url, const std::string& to) {
                return http && http(url, to).ok;
            };
        }
        maiz::install_location(maiz::android_location(aapp->activity));
        maiz::install_radio(maiz::android_radio(aapp->activity)); // off until switched on in Migos
        /* THE MULTICAST LOCK, held while the LAN beacon runs (2026-10-14).
         * Without it Android's Wi-Fi drops the broadcast and multicast it
         * receives: the phone was heard by a desktop but never heard one, which
         * a home router that turns multicast into unicast happens to hide. */
        app.on_lan_listening = [&s](bool on) -> std::string {
            s.lan_wanted = on;
            sync_lan_lock(s); // held only while in front (Shell::lan_lock)
            if (!*s.lan_lock) return {};
            return (*s.lan_lock)->held() ? std::string() : (*s.lan_lock)->error();
        };
        app.on_load_texture = gl_load_texture;
        /* Which app this APK is: the full Hormiga, or one of its dedicated
         * siblings (Calendar, Maps, Notes). The flavour library carries the
         * HORMIGA_APP_FLAVOR compile definition; a full build stays Full. */
        app.phone_flavor = hormiga::phone::default_flavor();
        app.enable_phone(true, maiz::android_text_input(s.aapp->activity), density, app.phone_flavor);
        const bool first_run = !std::filesystem::exists(app.base_dir / app.state_name); // before init makes it
        app.init();
        // a phone reopens the database it had; a new install starts EMPTY, not the demo
        app.open_default_database(true, first_run);
        app.resumed(); // the file may have changed while this app was closed: as on coming back
        s.app_ready = true;
        // started by "Open with Void Hormiga" on a .miga: it arrives like a pick
        maiz::android_opened_document(s.aapp->activity, (app.base_dir / "incoming").string());
    }
    s.backends_ready = true;
}

void backends_down(Shell& s) {
    if (!s.backends_ready) return;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplAndroid_Shutdown();
    egl_term(s);
    // the context is gone, and every picture's texture id with it: they reload
    // on return (the photo picker sends the app here every time)
    if (s.app_ready) s.app.gl_context_lost();
    s.backends_ready = false; // the app (and ImGui context) survive backgrounding
}

void on_cmd(android_app* a, int32_t cmd) {
    Shell& s = *(Shell*)a->userData;
    lively(s, 1.0); // a new window, a rotation, coming back: draw it at once
    switch (cmd) {
    case APP_CMD_GAINED_FOCUS:
        s.foreground = true;
        sync_lan_lock(s);
        break;
    case APP_CMD_INIT_WINDOW: backends_up(s); break;
    case APP_CMD_TERM_WINDOW: backends_down(s); break;
    // leaving the foreground: save now, since Android may end the process
    // without another word (the desktop saves on close; a phone never closes).
    // shutdown() also releases the Human floor claim, which an agent would wait
    // on; no agent runs on a phone, so the floor has nobody to hold it from.
    case APP_CMD_RESUME: // "Open with" on a .miga while Hormiga was already running
        s.foreground = true;
        sync_lan_lock(s);
        if (s.app_ready) {
            maiz::android_opened_document(a->activity, (s.app.base_dir / "incoming").string());
            // another Hormiga app may have changed the database in the shared
            // folder meanwhile (folder_sync.cpp): read it on the next frame
            s.app.resumed();
        }
        break;
    case APP_CMD_PAUSE:
        s.foreground = false;
        sync_lan_lock(s); // not while in the background: it keeps the Wi-Fi awake
        if (s.app_ready) s.app.shutdown();
        break;
    case APP_CMD_SAVE_STATE:
        if (s.app_ready) s.app.shutdown();
        break;
    default: break;
    }
}

/* FINGERS GO THROUGH VOID MAIZ'S TOUCH GATE (2026-09-27): it decides whether a
 * touch is a tap, a press, a scroll or a pinch, and tells ImGui only that, so a
 * scrolling finger lights nothing up. Every sample Android batched into one
 * move event (the historical ones) goes in with its own time, which is what
 * makes a fling's speed right. A mouse or a stylus goes to ImGui as before. */
bool gate_motion(AInputEvent* ev) {
    if (AInputEvent_getType(ev) != AINPUT_EVENT_TYPE_MOTION) return false;
    if (AMotionEvent_getToolType(ev, 0) != AMOTION_EVENT_TOOL_TYPE_FINGER) return false;
    maiz::TouchGate& g = maiz::default_touch_gate();
    const int32_t action = AMotionEvent_getAction(ev);
    const int32_t kind = action & AMOTION_EVENT_ACTION_MASK;
    const size_t index =
        (size_t)((action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
    const double t = (double)AMotionEvent_getEventTime(ev) * 1e-9;
    auto id = [&](size_t i) { return (int)AMotionEvent_getPointerId(ev, i); };
    switch (kind) {
    case AMOTION_EVENT_ACTION_DOWN:
    case AMOTION_EVENT_ACTION_POINTER_DOWN:
        maiz::touch_gate_down(g, id(index), AMotionEvent_getX(ev, index), AMotionEvent_getY(ev, index), t);
        break;
    case AMOTION_EVENT_ACTION_MOVE: {
        const size_t n = AMotionEvent_getPointerCount(ev);
        const size_t hist = AMotionEvent_getHistorySize(ev);
        for (size_t h = 0; h < hist; ++h)
            for (size_t i = 0; i < n; ++i)
                maiz::touch_gate_move(g, id(i), AMotionEvent_getHistoricalX(ev, i, h),
                                      AMotionEvent_getHistoricalY(ev, i, h),
                                      (double)AMotionEvent_getHistoricalEventTime(ev, h) * 1e-9);
        for (size_t i = 0; i < n; ++i)
            maiz::touch_gate_move(g, id(i), AMotionEvent_getX(ev, i), AMotionEvent_getY(ev, i), t);
        break;
    }
    case AMOTION_EVENT_ACTION_UP:
    case AMOTION_EVENT_ACTION_POINTER_UP:
        maiz::touch_gate_up(g, id(index), AMotionEvent_getX(ev, index), AMotionEvent_getY(ev, index), t);
        break;
    case AMOTION_EVENT_ACTION_CANCEL: maiz::touch_gate_cancel(g); break;
    default: break;
    }
    return true;
}

int32_t on_input(android_app* a, AInputEvent* ev) {
    Shell& s = *(Shell*)a->userData;
    if (!s.backends_ready) return 0;
    lively(s); // a touch, a key: draw at the screen's rate for a moment
    if (s.app_ready && gate_motion(ev)) return 1;
    return ImGui_ImplAndroid_HandleInputEvent(ev);
}

void render_frame(Shell& s) {
    // what the system's picker or save dialog answered, between frames (never
    // mid-frame: an arriving .miga replaces the whole database)
    for (maiz::DocumentResult r; maiz::android_take_document(s.aapp->activity, r);)
        s.app.document_arrived(r.request, r.status, r.path, r.name);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame();
    ImGui::NewFrame();
    if (++s.safe_age > 30) {
        s.safe = maiz::android_safe_area(s.aapp->activity);
        s.safe_age = 0;
    }
    maiz::reserve_safe_area(s.safe); // before the phone's own bars, which then sit inside it
    maiz::touch_gate_frame(maiz::default_touch_gate(), s.density); // taps, presses, scrolls, pinches
    s.app.frame(); // the phone front-end: it runs the platform keyboard itself
    /* What still moves without a new event: a finger held still (a press
     * arming), a list gliding, text being typed (the keyboard's characters
     * arrive by JNI, not through the looper). */
    {
        const maiz::TouchGate& g = maiz::default_touch_gate();
        if (g.mode != maiz::TouchGate::Mode::Idle || g.gliding || g.scrolling || ImGui::GetIO().WantTextInput ||
            ImGui::IsAnyMouseDown())
            lively(s, 0.5);
    }
    /* SHARING KEEPS THE SCREEN ON (2026-12-07). A phone is findable only while
     * Hormiga is in front: in the background Android pauses it, then freezes
     * the process, and its beacon stops. The author shared from a phone, went
     * to the laptop, and the laptop found nothing. So while this phone shares
     * a database or joins one, its screen stays on; the person who asks to join
     * also needs it on, to be allowed in. Off again the moment it stops. */
    {
        const bool keep = LanRuntime::wants_screen_on(s.app);
        if (keep != s.screen_kept) {
            s.screen_kept = keep;
            ANativeActivity_setWindowFlags(s.aapp->activity, keep ? AWINDOW_FLAG_KEEP_SCREEN_ON : 0,
                                           keep ? 0 : AWINDOW_FLAG_KEEP_SCREEN_ON);
        }
    }
    ImGui::Render();
    EGLint w = 0, h = 0;
    eglQuerySurface(s.display, s.surface, EGL_WIDTH, &w);
    eglQuerySurface(s.display, s.surface, EGL_HEIGHT, &h);
    glViewport(0, 0, w, h);
    const ImVec4 bg = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
    glClearColor(bg.x, bg.y, bg.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    eglSwapBuffers(s.display, s.surface);
}

} // namespace

void android_main(android_app* a) {
    Shell s;
    s.aapp = a;
    a->userData = &s;
    a->onAppCmd = on_cmd;
    a->onInputEvent = on_input;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr; // the phone's layout is its own, not imgui's

    while (true) {
        int events;
        android_poll_source* source;
        /* Render-driven while something moves (Shell::lively_until); otherwise
         * wait for an event, but no longer than kIdleMs; with no window, wait. */
        const int wait_ms = !s.backends_ready ? -1 : now_s() < s.lively_until ? 0 : kIdleMs;
        while (ALooper_pollOnce(wait_ms, nullptr, &events, (void**)&source) >= 0) {
            if (source) source->process(a, source);
            if (a->destroyRequested) {
                if (s.app_ready) s.app.shutdown();
                backends_down(s);
                ImGui::DestroyContext();
                return;
            }
            if (s.backends_ready) break; // drain later; keep frames coming
        }
        if (s.backends_ready) render_frame(s);
    }
}

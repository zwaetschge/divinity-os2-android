package ch.plum.divinityos2;

import android.app.ActivityManager;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Build;
import android.os.Bundle;
import android.util.DisplayMetrics;
import android.util.Log;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.RelativeLayout;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

/**
 * Runs Divinity: Original Sin 2 — Definitive Edition in a dedicated :game process:
 * SDL3 hosts the window, input, and audio; libmain.so hosts the Win64 runtime, Clean-Room
 * Cranelift ARM64 Lazy JIT (with optional Self-Build AOT bundle seeding), and Direct3D 11 via DXVK Native.
 */
public class Dos2Activity extends SDLActivity {
    static final int RENDER_MAX = 1280;
    static final int RENDER_MAX_LOW_RAM = 960;
    static final long LOW_RAM_BYTES = 9L << 30;

    @Override protected String[] getLibraries() {
        return new String[] { "SDL3", "main" };
    }

    @Override protected String[] getArguments() {
        return new String[] {
            Launcher.gameDir(this).getAbsolutePath(),
            Launcher.userDir(this).getAbsolutePath()
        };
    }

    static native void nativeSetPad(int buttons, int lt, int rt, int lx, int ly, int rx, int ry);
    static native void nativeTap(float x, float y);
    static native void nativeLook(float dx, float dy);
    static native boolean nativeCursorShown();

    private PadView padView;

    private void seedOptionalAotBundles() {
        try {
            String[] list = getAssets().list("aot");
            if (list == null || list.length == 0) return;
            File dstDir = Launcher.jitCacheDir(this);
            dstDir.mkdirs();
            byte[] buf = new byte[1 << 16];
            for (String name : list) {
                if (!name.endsWith(".bin")) continue;
                File dst = new File(dstDir, name);
                if (dst.isFile() && dst.length() > 0) continue;
                File tmp = new File(dstDir, name + ".tmp");
                try (InputStream in = getAssets().open("aot/" + name);
                     FileOutputStream out = new FileOutputStream(tmp)) {
                    int n;
                    while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                }
                if (!tmp.renameTo(dst)) tmp.delete();
            }
        } catch (Throwable ignored) { }
    }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        try { startService(new Intent(this, GameTaskService.class)); } catch (Throwable ignored) {}
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P && getWindow() != null) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        if (mSurface == null) return;
        seedOptionalAotBundles();
        SharedPreferences prefs = getSharedPreferences(Launcher.PREFS, MODE_PRIVATE);

        String touchMode = prefs.getString(Launcher.PREF_TOUCH_MODE, "auto");
        if (mLayout != null && !"off".equals(touchMode)) {
            padView = new PadView(this, "on".equals(touchMode));
            mLayout.addView(padView, new RelativeLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        }

        CustomDriverManager drvMgr = new CustomDriverManager(this, prefs);
        String drvMode = drvMgr.getMode();
        nativeSetenv("HP_VK_DRIVER", drvMode);
        nativeSetenv("HP_CACHE_DIR", getCacheDir().getAbsolutePath());
        if (drvMgr.hasDdTurnip()) {
            nativeSetenv("HP_VK_DD_DIR", drvMgr.getDdDir());
            nativeSetenv("HP_VK_DD_LIB", drvMgr.getDdLib());
            nativeSetenv("HP_VK_DD_NAME", drvMgr.getDdName());
            nativeSetenv("HP_VK_DD_DESC", drvMgr.getDdDescription());
        } else {
            nativeSetenv("HP_VK_DD_DIR", "");
            nativeSetenv("HP_VK_DD_LIB", "");
            nativeSetenv("HP_VK_DD_NAME", "");
            nativeSetenv("HP_VK_DD_DESC", "");
        }
        if ("custom".equals(drvMode) && drvMgr.hasInstalled()) {
            nativeSetenv("HP_VK_DRIVER_DIR", drvMgr.getDir());
            nativeSetenv("HP_VK_DRIVER_LIB", drvMgr.getLib());
            nativeSetenv("HP_VK_DRIVER_NAME", drvMgr.getName());
        } else {
            nativeSetenv("HP_VK_DRIVER_DIR", "");
            nativeSetenv("HP_VK_DRIVER_LIB", "");
            nativeSetenv("HP_VK_DRIVER_NAME", "");
        }

        int preset = prefs.getInt(Launcher.PREF_PRESET, 1);
        int fps = prefs.getInt(Launcher.PREF_FPS, 60);
        nativeSetenv("HP_PRESET", String.valueOf(preset));
        if (fps > 0) {
            nativeSetenv("DXVK_FRAME_RATE", String.valueOf(fps));
            nativeSetenv("HP_FPS_LIMIT", String.valueOf(fps));
            if (getWindow() != null) {
                WindowManager.LayoutParams wlp = getWindow().getAttributes();
                wlp.preferredRefreshRate = (fps <= 30 || fps == 60) ? 60f : (float) fps;
                getWindow().setAttributes(wlp);
            }
        } else {
            nativeSetenv("DXVK_FRAME_RATE", "0");
            nativeSetenv("HP_FPS_LIMIT", "0");
        }

        ActivityManager am = (ActivityManager) getSystemService(ACTIVITY_SERVICE);
        ActivityManager.MemoryInfo mi = new ActivityManager.MemoryInfo();
        boolean lowRam = false;
        if (am != null) {
            am.getMemoryInfo(mi);
            lowRam = mi.totalMem > 0 && mi.totalMem <= LOW_RAM_BYTES;
        }
        int defaultMax = lowRam ? RENDER_MAX_LOW_RAM : RENDER_MAX;
        int maxW = prefs.getInt(Launcher.PREF_RES_W, defaultMax);
        if (maxW > 0) {
            DisplayMetrics dm = new DisplayMetrics();
            getWindowManager().getDefaultDisplay().getRealMetrics(dm);
            int w = Math.max(dm.widthPixels, dm.heightPixels);
            int h = Math.min(dm.widthPixels, dm.heightPixels);
            if (w > maxW) {
                int sw = maxW;
                int sh = Math.max(256, Math.round((float) h * maxW / w / 16f) * 16);
                Log.i("DOS2", "render surface " + sw + "x" + sh + " (display " + w + "x" + h + (lowRam ? ", low-RAM" : "") + ")");
                mSurface.setLayoutParams(new RelativeLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
                mSurface.getHolder().setFixedSize(sw, sh);
                nativeSetenv("W64_RENDER_SIZE", sw + "x" + sh);
            }
        }
    }

    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int kc = e.getKeyCode();
        if (padView != null && e.getDeviceId() > 0) {
            if (kc != KeyEvent.KEYCODE_BACK && kc != KeyEvent.KEYCODE_VOLUME_UP
                    && kc != KeyEvent.KEYCODE_VOLUME_DOWN && kc != KeyEvent.KEYCODE_VOLUME_MUTE) {
                InputDevice dev = e.getDevice();
                if (PadView.isRealGamepadDevice(dev)) padView.onHardwareGamepadInput();
            }
        }
        return super.dispatchKeyEvent(e);
    }

    @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if (e.getDeviceId() > 0 && PadView.isRealGamepadDevice(e.getDevice())) {
            if (padView != null) {
                float ax = Math.abs(e.getAxisValue(MotionEvent.AXIS_X));
                float ay = Math.abs(e.getAxisValue(MotionEvent.AXIS_Y));
                float rx = Math.abs(e.getAxisValue(MotionEvent.AXIS_Z));
                float ry = Math.abs(e.getAxisValue(MotionEvent.AXIS_RZ));
                if (ax > 0.25f || ay > 0.25f || rx > 0.25f || ry > 0.25f) {
                    padView.onHardwareGamepadInput();
                }
            }
        }
        return super.dispatchGenericMotionEvent(e);
    }

    @Override protected void onDestroy() {
        super.onDestroy();
        /* Dedicated :game process terminates cleanly so re-launch never needs Force Stop. */
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}

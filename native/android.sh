#!/bin/bash
set -eu
src=$PWD
mkdir -p "$WORK"/{jni/src,classes,res/drawable,dex}
cd "$WORK"
ln -sfn "$SDL" jni/SDL
echo 'include $(call all-subdir-makefiles)' >jni/Android.mk
cat >jni/Application.mk <<'EOF'
APP_ABI := arm64-v8a x86_64
APP_PLATFORM := android-24
APP_STL := c++_static
APP_SUPPORT_FLEXIBLE_PAGE_SIZES := true
EOF
cat >jni/src/Android.mk <<'EOF'
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := main
LOCAL_SRC_FILES := main.cpp
LOCAL_CPPFLAGS := -std=c++17 -O2
LOCAL_C_INCLUDES := $(LOCAL_PATH) $(LOCAL_PATH)/../SDL/include
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -lGLESv2 -llog -landroid
include $(BUILD_SHARED_LIBRARY)
EOF
cp "$src"/*.h "$src"/main.cpp "$src"/font.inc jni/src
ln -sfn "$GLM"/glm jni/src/glm
"$NDK"/ndk-build -j4 APP_MODULES="main SDL2"
cat > AndroidManifest.xml <<'EOF'
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="games.riftzip.nativegame" android:versionCode="200" android:versionName="0.2.0">
<uses-sdk android:minSdkVersion="24" android:targetSdkVersion="35"/>
<uses-permission android:name="android.permission.INTERNET"/>
<uses-feature android:glEsVersion="0x00020000" android:required="true"/>
<application android:label="RiftZip" android:icon="@drawable/icon" android:theme="@android:style/Theme.Material.NoActionBar.Fullscreen" android:allowBackup="false">
<activity android:name="org.libsdl.app.RiftActivity" android:screenOrientation="sensorLandscape" android:configChanges="orientation|screenSize|keyboardHidden|keyboard|navigation|uiMode|screenLayout|smallestScreenSize|locale|density" android:exported="true">
<intent-filter><action android:name="android.intent.action.MAIN"/><category android:name="android.intent.category.LAUNCHER"/></intent-filter>
</activity>
</application></manifest>
EOF
python3 -c "import cairosvg; cairosvg.svg2png(url='$src/../icon.svg',write_to='res/drawable/icon.png',output_width=192,output_height=192)"
javac -source 8 -target 8 -classpath "$ANDROID_JAR" -d classes "$SDL"/android-project/app/src/main/java/org/libsdl/app/*.java "$src"/RiftActivity.java
"$BT"/d8 --min-api 24 --lib "$ANDROID_JAR" --output dex $(find classes -name '*.class')
"$BT"/aapt package -f -M AndroidManifest.xml -S res -I "$ANDROID_JAR" -F temp.apk
mkdir -p lib; cp -r libs/* lib/
cp dex/classes.dex .
zip -q -r temp.apk lib classes.dex
"$BT"/zipalign -f 4 temp.apk aligned.apk
if [ ! -f preview.keystore ]; then
keytool -genkeypair -keystore preview.keystore -storepass android -alias androiddebugkey -keyalg RSA -validity 9999 -dname CN=Android
fi
"$BT"/apksigner sign --ks preview.keystore --ks-pass pass:android --out "$OUT/RiftZip.apk" aligned.apk
"$BT"/apksigner verify "$OUT/RiftZip.apk"
